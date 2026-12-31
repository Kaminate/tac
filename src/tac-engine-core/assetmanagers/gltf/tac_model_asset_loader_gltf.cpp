#include "tac_model_asset_loader_gltf.h" // self-inc

#include "tac-engine-core/assetmanagers/gltf/tac_gltf.h"
#include "tac-engine-core/assetmanagers/tac_mesh.h"
#include "tac-engine-core/assetmanagers/tac_model_asset_manager_backend.h"
#include "tac-engine-core/asset/tac_asset.h"
#include "tac-rhi/render3/tac_render_api.h"
#include "tac-std-lib/containers/tac_array.h"
#include "tac-std-lib/containers/tac_vector.h"
#include "tac-std-lib/error/tac_error_handling.h"
#include "tac-std-lib/math/tac_math.h"
#include "tac-std-lib/string/tac_short_fixed_string.h"


namespace Tac
{

  struct LoadedGltfData
  {
    void Load( const AssetPathStringView& path, Errors& errors )
    {
      TAC_CALL( mFileBytes = LoadAssetPath( path, errors ) );

      const cgltf_options options{};

      TAC_GLTF_CALL( cgltf_parse, &options, mFileBytes.data(), mFileBytes.size(), &parsedData );

      TAC_GLTF_CALL( cgltf_validate, parsedData );

      // gltf directories must end with '/'
      const ShortFixedString basePath{ ShortFixedString::Concat( path.GetDirectory(),
                                                                  StringView( "/" ) ) };

      TAC_GLTF_CALL( cgltf_load_buffers, &options, parsedData, basePath.data() );
    }

    ~LoadedGltfData()
    {
      cgltf_free( parsedData );
    }

    // Some of the parsed data may point into the mFileBytes string
    String      mFileBytes {};
    cgltf_data* parsedData {};
  };

  static void TryGenerateCPUMeshNormals( CPUMesh& meshData )
  {
    if( !meshData.mNormals.empty() )
      return;

    if( meshData.mIndexes.empty() )
      return;

    const int nIndexes{ meshData.mIndexes.size() };
    TAC_ASSERT( nIndexes % 3 == 0 );
    meshData.mNormals.resize( meshData.mPositions.size() );
    struct TriIndexes
    {
      CPUMesh::IndexType i0;
      CPUMesh::IndexType i1;
      CPUMesh::IndexType i2;
    };

    for( TriIndexes* tri{ ( TriIndexes* )meshData.mIndexes.begin() };
         tri < ( TriIndexes* )meshData.mIndexes.end();
         tri++ )
    {
      const v3 v0{ meshData.mPositions[ tri->i0 ].xyz() };
      const v3 v1{ meshData.mPositions[ tri->i1 ].xyz() };
      const v3 v2{ meshData.mPositions[ tri->i2 ].xyz() };
      const v3 normal{ Normalize( Cross( v1 - v0, v2 - v0 ) ) };
      meshData.mNormals[ tri->i0 ] = normal;
      meshData.mNormals[ tri->i1 ] = normal;
      meshData.mNormals[ tri->i2 ] = normal;
    }
  }

  static void TryGenerateCPUMeshTangents( CPUMesh& meshData )
  {
    if( meshData.mPositions.empty() || meshData.mTexCoords.empty() || meshData.mNormals.empty() )
      return;

    Vector< v4 >& mPositions{ meshData.mPositions };
    Vector< v2 >& mTexCoords{ meshData.mTexCoords };
    Vector< v3 >& mNormals{ meshData.mNormals };
    Vector< v3i > mTriangles;
    for( int i{}; i < meshData.mIndexes.size() / 3; ++i )
    {
      const v3i tri
      {
        ( int )meshData.mIndexes[ ( i * 3 ) + 0 ],
        ( int )meshData.mIndexes[ ( i * 3 ) + 1 ],
        ( int )meshData.mIndexes[ ( i * 3 ) + 2 ],
      };
      mTriangles.push_back( tri );
    }

    //static_assert( is_same<int, CPUMesh::IndexType>::value );

    // https://learnopengl.com/Advanced-Lighting/Normal-Mapping

    const int nVerts{ mPositions.size() };
    const int nTexCoords{ mTexCoords.size() };
    const int nTris{ mTriangles.size() };

    Vector< v3 > tan0( nVerts, {} );
    Vector< v3 > tan1( nVerts, {} );
    meshData.mTangents.resize( nVerts );
    meshData.mBitangents.resize( nVerts );
    if( nTexCoords != nVerts )
      return;

    for( int i{}; i < nTris; ++i )
    {
      //
      //    B
      //    ^
      //    |
      //    +------------------+
      //    |                  |
      // p2 ._____             |
      //    |\    \_____       |
      //    | \         \_____ |
      //    |  \              \. p1
      //    |   \            _/|
      //    |    \         _/  |
      //    |     \      _/    |
      //    |      \   _/      |
      //    |       \ /        |
      //    +--------.---------+--> T
      //            p0
      //
      // du1 = p1.u - p0.u
      // du2 = p2.u - p0.u
      // dv1 = p1.v - p0.v
      // dv2 = p2.v - p0.v
      //
      // E1 = p1.xyz - p0.xyz
      // E2 = p2.xyz - p0.xyz
      //
      // E1 = du1 * T + dv1 * B
      // E2 = du2 * T + dv2 * B
      //
      // [ E1x E1y E1z ] = [ du1 dv1 ] [ Tx Ty Tz ]
      // [ E2x E2y E2z ]   [ du2 dv2 ] [ Bx By Bz ]
      //
      //  [ Tx Ty Tz ] =             1             [ dv2 -dv1 ] [ E1x E1y E1x ]
      //  [ Bx By Bz ]   ------------------------  [ -du2 du1 ] [ E2x E2y E2z ]
      //                 ( du1 * dv2 - du2 * dv1 )

      const v3i tri{ mTriangles[ i ] };
      const int i0{ tri[ 0 ] };
      int const i1{ tri[ 1 ] };
      const int i2{ tri[ 2 ] };

      const v3 p0{ mPositions[ i0 ].xyz() };
      const v3 p1{ mPositions[ i1 ].xyz() };
      const v3 p2{ mPositions[ i2 ].xyz() };

      const v2 uv0{ mTexCoords[ i0 ] };
      const v2 uv1{ mTexCoords[ i1 ] };
      const v2 uv2{ mTexCoords[ i2 ] };

      const v3 E1{ p1 - p0 };
      const v3 E2{ p2 - p0 };

      const float du1 { ( uv1 - uv0 )[ 0 ] };
      const float dv1 { ( uv1 - uv0 )[ 1 ] };
      const float du2 { ( uv2 - uv0 )[ 0 ] };
      const float dv2 { ( uv2 - uv0 )[ 1 ] };


      const float r{ 1 / ( du1 * dv2 - du2 * dv1 ) };

      const v3 T{ r * v3( Dot( v2{ dv2, -dv1 }, v2{ E1.x, E2.x } ),
                          Dot( v2{ dv2, -dv1 }, v2{ E1.y, E2.y } ),
                          Dot( v2{ dv2, -dv1 }, v2{ E1.z, E2.z } ) ) };
      const v3 B{ r * v3( Dot( v2{ -du2, du1 }, v2{ E1.x, E2.x } ),
                          Dot( v2{ -du2, du1 }, v2{ E1.y, E2.y } ),
                          Dot( v2{ -du2, du1 }, v2{ E1.z, E2.z } ) ) };

      // += instead of = because it will be normalized later to compute an average
      tan0[ i0 ] += T;
      tan0[ i1 ] += T;
      tan0[ i2 ] += T;

      tan1[ i0 ] += B;
      tan1[ i1 ] += B;
      tan1[ i2 ] += B;
    }

    for( int i{}; i < nVerts; ++i )
    {
      const v3 n{ mNormals[ i ] };
      v3 t{ tan0[ i ] };
      v3 b{ tan1[ i ] };

      // gram shmidt
      t = Normalize( t - n * Dot( n, t ) );
      b = Normalize( b - n * Dot( n, b ) );
      b = Normalize( b - t * Dot( t, b ) );

      meshData.mTangents[ i ] = t;
      meshData.mBitangents[ i ] = b;
    }
  }

  template< typename T >
  static void AppendCPUMeshAttribute( dynmc Vector< T >& ts,
                                      const cgltf_primitive* parsedPrim,
                                      const Render::Attribute attrib,
                                      const int oldVertexCount,
                                      const T& defaultValue,
                                      Errors& errors )
  {
    const cgltf_attribute_type gltfAttributeType{ glTF_AttributeFromTac( attrib ) };
    const cgltf_attribute* gltfAttribute{ glTF_FindAttribute( parsedPrim, gltfAttributeType ) };
    if( !gltfAttribute )
    {
      // Previous primitives had this attribute, but this one doesn't
      if( !ts.empty() )
        ts.resize( oldVertexCount + ( int )parsedPrim->attributes[ 0 ].data->count, defaultValue );
      return;
    }

    // In case the previous primitives didn't have this attribute
    ts.resize( oldVertexCount, defaultValue );

    const int count{ ( int )gltfAttribute->data->count };
    for( int i{}; i < count; ++i )
    {
      Array< float, 4 > value{}; // cgltf doesnt have to use all 4
      static_assert( sizeof( T ) <= sizeof( value ) );
      const float* defaultFloats{ defaultValue.data() };
      MemCpy( value.data(), defaultFloats, sizeof( T ) );
      const bool readOk{ ( bool )cgltf_accessor_read_float( gltfAttribute->data, i, value.data(), value.size() ) };
      TAC_RAISE_ERROR_IF( !readOk, "The gltf is missing buffer data" );

      T t{};
      MemCpy( t.data(), value.data(), sizeof( T ) );
      ts.push_back( t );
    }
  }

  static void AppendCPUMeshData( dynmc CPUMesh& cpuMesh,
                                 const cgltf_primitive* parsedPrim,
                                 const StringView name,
                                 Errors& errors )
  {
    TAC_RAISE_ERROR_IF( parsedPrim->type != cgltf_primitive_type_triangles,
                        String() + "Only triangle lists are supported ( " + name + " )" );

    // The primitive's indices are relative to its own vertices
    const int oldVertexCount{ cpuMesh.mPositions.size() };
    const int oldIndexCount{ cpuMesh.mIndexes.size() };

    TAC_CALL( AppendCPUMeshAttribute(
      cpuMesh.mPositions, parsedPrim, Render::Attribute::Position, oldVertexCount, v4( 0, 0, 0, 1 ), errors ) );
    TAC_CALL( AppendCPUMeshAttribute(
      cpuMesh.mTexCoords, parsedPrim, Render::Attribute::Texcoord, oldVertexCount, v2{}, errors ) );
    TAC_CALL( AppendCPUMeshAttribute(
      cpuMesh.mNormals, parsedPrim, Render::Attribute::Normal, oldVertexCount, v3{}, errors ) );
    TAC_CALL( AppendCPUMeshAttribute(
      cpuMesh.mColors, parsedPrim, Render::Attribute::Color, oldVertexCount, v4( 1, 1, 1, 1 ), errors ) );

    const int newVertexCount{ cpuMesh.mPositions.size() };

    if( parsedPrim->indices )
    {
      const int primIndexCount{ ( int )parsedPrim->indices->count };
      TAC_RAISE_ERROR_IF( primIndexCount % 3 != 0,
                          String() + "The index count isn't a multiple of 3 ( " + name + " )" );
      TAC_ASSERT( parsedPrim->indices->type == cgltf_type_scalar ); // checked by cgltf_validate

      cpuMesh.mIndexes.resize( oldIndexCount + primIndexCount );

      for( int ii{}; ii < primIndexCount; ++ii )
        cpuMesh.mIndexes[ oldIndexCount + ii ] =
          oldVertexCount + ( CPUMesh::IndexType )cgltf_accessor_read_index( parsedPrim->indices, ii );
    }
    else
    {
      TAC_RAISE_ERROR_IF( ( newVertexCount - oldVertexCount ) % 3 != 0,
                          String() + "The vertex count isn't a multiple of 3 ( " + name + " )" );
      for( int i{ oldVertexCount }; i < newVertexCount; ++i )
        cpuMesh.mIndexes.push_back( i );
    }

    cpuMesh.mSubMeshes.push_back(
      CPUSubMesh
      {
        .mName        { name },
        .mFirstVertex { oldVertexCount },
        .mVertexCount { newVertexCount - oldVertexCount },
        .mFirstIndex  { oldIndexCount },
        .mIndexCount  { cpuMesh.mIndexes.size() - oldIndexCount },
      } );
  }

  static auto LoadCPUMeshFromGltf( ModelAssetManager::Params params, Errors& errors ) -> CPUMesh
  {
    LoadedGltfData loadedData;
    TAC_CALL_RET( loadedData.Load( params.mPath, errors ) );

    const cgltf_data* parsedData{ loadedData.parsedData };

    const int meshCount{ ( int )parsedData->meshes_count };
    TAC_RAISE_ERROR_IF_RETURN( params.mModelIndex < 0 || params.mModelIndex >= meshCount,
                               String() + "Model index " + ToString( params.mModelIndex ) +
                               " is out of range, " + params.mPath + " has " + ToString( meshCount ) + " model(s)" );

    const cgltf_mesh* parsedMesh{ &parsedData->meshes[ params.mModelIndex ] };

    CPUMesh cpuMesh;
    const int primitiveCount{ ( int )parsedMesh->primitives_count };
    for( int iPrim{}; iPrim < primitiveCount; ++iPrim )
    {
      const cgltf_primitive* parsedPrim{ &parsedMesh->primitives[ iPrim ] };
      if( !parsedPrim->attributes_count )
        continue;

      String name{ params.mPath.GetFilename() };
      if( !( meshCount == 1 && primitiveCount == 1 ) )
      {
        name += ":";
        name += ToString( params.mModelIndex );
        name += ":";
        name += ToString( iPrim );
      }

      TAC_CALL_RET( AppendCPUMeshData( cpuMesh, parsedPrim, name, errors ) );
    }

    TryGenerateCPUMeshNormals( cpuMesh );
    TryGenerateCPUMeshTangents( cpuMesh );
    return cpuMesh;
  }

} // namespace Tac

void Tac::GltfLoaderInit()
{
  ModelLoadFunctionRegister( LoadCPUMeshFromGltf, ".gltf" );
  ModelLoadFunctionRegister( LoadCPUMeshFromGltf, ".glb" );
}
