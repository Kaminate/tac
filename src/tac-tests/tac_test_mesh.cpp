#include "tac_tests.h"

#include "tac-engine-core/assetmanagers/tac_mesh.h"
#include "tac-std-lib/error/tac_assert.h"

namespace Tac
{
  // Two triangles, each in their own submesh
  static auto MakeTwoSubMeshes() -> CPUMesh
  {
    CPUMesh cpuMesh;
    for( int i{}; i < 6; ++i )
    {
      const float f{ ( float )i };
      cpuMesh.mPositions.push_back( v4( f, f + 10, f + 20, 1 ) );
      cpuMesh.mTexCoords.push_back( v2( f + 30, f + 40 ) );
    }
    for( const CPUMesh::IndexType i : { 0, 1, 2, 5, 4, 3 } )
      cpuMesh.mIndexes.push_back( i );
    cpuMesh.mSubMeshes.push_back( CPUSubMesh{ .mVertexCount{ 3 }, .mIndexCount{ 3 } } );
    cpuMesh.mSubMeshes.push_back( CPUSubMesh{ .mFirstVertex{ 3 },
                                              .mVertexCount{ 3 },
                                              .mFirstIndex{ 3 },
                                              .mIndexCount{ 3 } } );
    return cpuMesh;
  }
}

void Tac::MeshUnitTest()
{
  // Raycasting a flattened mesh misses, instead of asserting that the transform has an inverse
  {
    CPUMesh triangle;
    for( const v3& v : { v3( -1, -1, 0 ), v3( 1, -1, 0 ), v3( 0, 1, 0 ) } )
      triangle.mPositions.push_back( v4( v, 1 ) );
    for( const CPUMesh::IndexType i : { 0, 1, 2 } )
      triangle.mIndexes.push_back( i );
    triangle.BuildBVH();

    const Ray ray{ .mOrigin{ 0, 0, 5 }, .mDirection{ 0, 0, -1 } };
    const v3 zero{};
    TAC_ASSERT( triangle.Raycast_worldspace( ray, m4::Identity() ).IsValid() );
    TAC_ASSERT( !triangle.Raycast_worldspace( ray, m4::Transform( v3( 1, 0, 1 ), zero, zero ) ).IsValid() );
    TAC_ASSERT( !triangle.Raycast_worldspace( ray, m4::Transform( zero, zero, zero ) ).IsValid() );
  }

  const CPUMesh cpuMesh{ MakeTwoSubMeshes() };
  const CPUSubMesh& subMesh{ cpuMesh.mSubMeshes[ 1 ] };

  // Indexes are relative to the submesh
  {
    const Vector< CPUMesh::IndexType > indexes{ cpuMesh.PackIndexes( subMesh ) };
    TAC_ASSERT( indexes.size() == 3 );
    TAC_ASSERT( indexes[ 0 ] == 2 && indexes[ 1 ] == 1 && indexes[ 2 ] == 0 );
  }

  // A different order than the default, with an attribute that the mesh doesn't have
  {
    struct Vtx
    {
      v2 mUV;
      v3 mNor;
      v3 mPos;
    };

    Render::VertexDeclarations vtxDecls;
    vtxDecls.push_back( Render::VertexDeclaration{
      .mAttribute         { Render::Attribute::Position },
      .mFormat            { Render::VertexAttributeFormat::GetVector3() },
      .mAlignedByteOffset { ( int )TAC_OFFSET_OF( Vtx, mPos ) } } );
    vtxDecls.push_back( Render::VertexDeclaration{
      .mAttribute         { Render::Attribute::Normal },
      .mFormat            { Render::VertexAttributeFormat::GetVector3() },
      .mAlignedByteOffset { ( int )TAC_OFFSET_OF( Vtx, mNor ) } } );
    vtxDecls.push_back( Render::VertexDeclaration{
      .mAttribute         { Render::Attribute::Texcoord },
      .mFormat            { Render::VertexAttributeFormat::GetVector2() },
      .mAlignedByteOffset { ( int )TAC_OFFSET_OF( Vtx, mUV ) } } );

    const Vector< char > bytes{ cpuMesh.PackVertices( subMesh, vtxDecls ) };
    TAC_ASSERT( bytes.size() == 3 * ( int )sizeof( Vtx ) );
    const Vtx* vtxs{ ( const Vtx* )bytes.data() };
    for( int i{}; i < 3; ++i )
    {
      const float f{ ( float )( i + 3 ) };
      TAC_ASSERT( vtxs[ i ].mPos == v3( f, f + 10, f + 20 ) );
      TAC_ASSERT( vtxs[ i ].mNor == v3( 0, 0, 0 ) );
      TAC_ASSERT( vtxs[ i ].mUV == v2( f + 30, f + 40 ) );
    }
  }

  // v4 positions keep their w
  {
    Render::VertexDeclarations vtxDecls;
    vtxDecls.push_back( Render::VertexDeclaration{
      .mAttribute { Render::Attribute::Position },
      .mFormat    { Render::VertexAttributeFormat::GetVector4() } } );

    const Vector< char > bytes{ cpuMesh.PackVertices( subMesh, vtxDecls ) };
    TAC_ASSERT( bytes.size() == 3 * ( int )sizeof( v4 ) );
    const v4* positions{ ( const v4* )bytes.data() };
    for( int i{}; i < 3; ++i )
      TAC_ASSERT( positions[ i ] == cpuMesh.mPositions[ i + 3 ] );
  }
}
