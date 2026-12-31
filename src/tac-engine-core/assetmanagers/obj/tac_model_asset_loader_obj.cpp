#include "tac_model_asset_loader_obj.h" // self-inc

#include "tac-engine-core/assetmanagers/tac_mesh.h"
#include "tac-engine-core/assetmanagers/tac_model_asset_manager_backend.h"
#include "tac-std-lib/algorithm/tac_algorithm.h"
#include "tac-std-lib/dataprocess/tac_text_parser.h"
#include "tac-std-lib/error/tac_error_handling.h"
#include "tac-engine-core/asset/tac_asset.h"
#include "tac-std-lib/math/tac_math.h"
#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/string/tac_string_view.h"

namespace Tac
{
  static auto WavefrontObjParseVertex( StringView line ) -> WavefrontObj::Vertex
  {
    ParseData parseData( line.begin(), line.end() );
    WavefrontObj::Vertex vertex;
    const int slashCount{ Count( line, '/' ) };
    if( slashCount == 0 )
    {
      vertex.miPosition = ( int )parseData.EatFloat().GetValue() - 1;
    }
    else if( slashCount == 1 )
    {
      vertex.miPosition = ( int )parseData.EatFloat().GetValue() - 1;
      parseData.EatStringExpected( "/" );
      vertex.miTexCoord = ( int )parseData.EatFloat().GetValue() - 1;
    }
    else if( slashCount == 2 )
    {
      vertex.miPosition = ( int )parseData.EatFloat().GetValue() - 1;
      parseData.EatStringExpected( "/" );
      if( line.find( "//" ) == line.npos )
        vertex.miTexCoord = ( int )parseData.EatFloat().GetValue() - 1;
      parseData.EatStringExpected( "/" );
      vertex.miNormal = ( int )parseData.EatFloat().GetValue() - 1;
    }
    return vertex;
  }

  // Splits faces with > 3 vertices into a triangle fan ( assumes the face is convex )
  static void WavefrontObjParseFace( ParseData* parseData, Vector< WavefrontObj::Face >& faces )
  {
    Vector< WavefrontObj::Vertex > vertexes;
    for( StringView word{ parseData->EatWord() }; !word.empty(); word = parseData->EatWord() )
      vertexes.push_back( WavefrontObjParseVertex( word ) );

    TAC_ASSERT_MSG( vertexes.size() >= 3, "Faces need at least 3 vertices" );
    for( int i{ 2 }; i < vertexes.size(); ++i )
      faces.push_back( WavefrontObj::Face{ { vertexes[ 0 ], vertexes[ i - 1 ], vertexes[ i ] } } );
  }

  static auto EatV2( ParseData* parseData ) -> v2
  {
    const float x { parseData->EatFloat().GetValue() };
    const float y { parseData->EatFloat().GetValue() };
    return { x, y };
  }

  static auto EatV3( ParseData* parseData ) -> v3
  {
    const float x { parseData->EatFloat().GetValue() };
    const float y { parseData->EatFloat().GetValue() };
    const float z { parseData->EatFloat().GetValue() };
    return { x, y, z };
  }

  static auto WavefrontObjGetCPUMeshData( const WavefrontObj& wavefrontObj, const StringView name ) -> CPUMesh
  {
    CPUMesh meshData;
    for( const WavefrontObj::Face& face : wavefrontObj.mFaces )
    {
      const v3 p0{ wavefrontObj.mPositions[ face.mVertexes[ 0 ].miPosition ] };
      const v3 p1{ wavefrontObj.mPositions[ face.mVertexes[ 1 ].miPosition ] };
      const v3 p2{ wavefrontObj.mPositions[ face.mVertexes[ 2 ].miPosition ] };
      const v3 faceNormal{ Normalize( Cross( p1 - p0, p2 - p0 ) ) };

      for( const WavefrontObj::Vertex& vertex : face.mVertexes )
      {
        meshData.mIndexes.push_back( ( CPUMesh::IndexType )meshData.mPositions.size() );
        meshData.mPositions.push_back( v4( wavefrontObj.mPositions[ vertex.miPosition ], 1 ) );
        meshData.mNormals.push_back( wavefrontObj.mNormals.empty()
                                     ? faceNormal
                                     : wavefrontObj.mNormals[ vertex.miNormal ] );
        if( !wavefrontObj.mTexCoords.empty() )
          meshData.mTexCoords.push_back( wavefrontObj.mTexCoords[ vertex.miTexCoord ] );
      }
    }

    if( !meshData.mIndexes.empty() )
      meshData.mSubMeshes.push_back(
        CPUSubMesh
        {
          .mName        { name },
          .mVertexCount { meshData.mPositions.size() },
          .mIndexCount  { meshData.mIndexes.size() },
        } );

    return meshData;
  }

  static auto WavefrontObjLoadCPUMesh( ModelAssetManager::Params params, Errors& errors ) -> CPUMesh
  {
    const AssetPathStringView assetPath{ params.mPath };
    TAC_DECL_RET( const String bytes{ LoadAssetPath( assetPath, errors ) } );
    const WavefrontObj wavefrontObj { WavefrontObj::Load( bytes.data(), bytes.size() ) };
    return WavefrontObjGetCPUMeshData( wavefrontObj, assetPath.GetFilename() );
  }

  void WavefrontObj::Init()
  {
    ModelLoadFunctionRegister( WavefrontObjLoadCPUMesh, ".obj" );
  }

  auto WavefrontObj::Load( const void* bytes, int byteCount ) -> WavefrontObj
  {
    ParseData                  parseData( ( const char* )bytes, byteCount );
    Vector< v3 >               normals;
    Vector< v2 >               texcoords;
    Vector< v3 >               positions;
    Vector< Face > faces;

    while( parseData.GetRemainingByteCount() )
    {
      const StringView line{ parseData.EatRestOfLine() };
      ParseData lineData( line.begin(), line.end() );
      const StringView word{ lineData.EatWord() };
      if( word == StringView( "f" ) )
        WavefrontObjParseFace( &lineData, faces );
      else if( word == StringView( "vn" ) )
        normals.push_back( EatV3( &lineData ) );
      else if( word == StringView( "vt" ) )
        texcoords.push_back( EatV2( &lineData ) );
      else if( word == StringView( "v" ) )
        positions.push_back( EatV3( &lineData ) );

      // Other lines are ignored ( comments, smoothing, groups, materials, ... )
    }

    return WavefrontObj
    {
      .mNormals   { normals },
      .mTexCoords { texcoords },
      .mPositions { positions },
      .mFaces     { faces },
    };
  }


} // namespace Tac

