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
  struct WavefrontObjVtxDeclCreator
  {
    static auto Create( const WavefrontObj& wavefrontObj  ) -> Render::VertexDeclarations
    {
      return WavefrontObjVtxDeclCreator( wavefrontObj ).mVertexDeclarations;
    }

  private:
    WavefrontObjVtxDeclCreator( const WavefrontObj& wavefrontObj )
    {
      if( !wavefrontObj.mPositions.empty() )
        AddAttribute( Render::Attribute::Position, Render::VertexAttributeFormat::GetVector3() );

      if( !wavefrontObj.mNormals.empty() )
        AddAttribute( Render::Attribute::Normal, Render::VertexAttributeFormat::GetVector3() );

      if( !wavefrontObj.mTexCoords.empty() )
        AddAttribute( Render::Attribute::Texcoord, Render::VertexAttributeFormat::GetVector2() );

      TAC_ASSERT( mVertexDeclarations.CalculateStride() == mRunningStride );
    };

    void AddAttribute( Render::Attribute attrib, Render::VertexAttributeFormat vaf )
    {
        const Render::VertexDeclaration vtxDecl
        {
          .mAttribute         { attrib },
          .mFormat            { vaf },
          .mAlignedByteOffset { mRunningStride },
        };
        mVertexDeclarations.push_back( vtxDecl );
        mRunningStride += vaf.CalculateTotalByteCount();
    }

    int                        mRunningStride{};
    Render::VertexDeclarations mVertexDeclarations;
  };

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

  static auto WavefrontObjGetCPUMeshData( const WavefrontObj& wavefrontObj ) -> CPUMesh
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

    return meshData;
  }

  static auto WavefrontObjConvertToMesh( const StringView& name,
                                         const WavefrontObj& wavefrontObj,
                                         const Render::VertexDeclarations& vertexDeclarations,
                                         Errors& errors ) -> Mesh
  {
    const int stride { vertexDeclarations.CalculateStride() };

    Vector< char > dstVtxBytes;
    Vector< char > dstIdxBytes;
    Vector< char > vertexBytes( stride );

    for( const WavefrontObj::Face& face : wavefrontObj.mFaces )
    {
      for( int iTriVert {}; iTriVert < 3; ++iTriVert )
      {
        const WavefrontObj::Vertex& tri { face.mVertexes[ iTriVert ] };

        MemSet( vertexBytes.data(), 0, vertexBytes.size() );

        for( const Render::VertexDeclaration& decl : vertexDeclarations )
        {
          const int nPos{ wavefrontObj.mPositions.size() };
          if( decl.mAttribute == Render::Attribute::Position && nPos )
          {
            TAC_ASSERT( decl.mFormat.mElementCount == 3 );
            TAC_ASSERT( decl.mFormat.mPerElementByteCount == sizeof( float ) );
            TAC_ASSERT( decl.mFormat.mPerElementDataType == Render::GraphicsType::real );
            TAC_ASSERT_INDEX( tri.miPosition, wavefrontObj.mPositions.size() );
            MemCpy( vertexBytes.data() + decl.mAlignedByteOffset,
                    wavefrontObj.mPositions[ tri.miPosition ].data(),
                    sizeof( v3 ) );

          }

          const int nNor{ wavefrontObj.mNormals.size() };
          if( decl.mAttribute == Render::Attribute::Normal && nNor )
          {
            TAC_ASSERT( decl.mFormat.mElementCount == 3 );
            TAC_ASSERT( decl.mFormat.mPerElementByteCount == sizeof( float ) );
            TAC_ASSERT( decl.mFormat.mPerElementDataType == Render::GraphicsType::real );
            TAC_ASSERT_INDEX( tri.miNormal, wavefrontObj.mNormals.size() );
            MemCpy( vertexBytes.data() + decl.mAlignedByteOffset,
                    wavefrontObj.mNormals[ tri.miNormal ].data(),
                    sizeof( v3 ) );
          }

          const int nUV{ wavefrontObj.mTexCoords.size() };
          if( decl.mAttribute == Render::Attribute::Texcoord && nUV )
          {
            TAC_ASSERT( decl.mFormat.mElementCount == 2 );
            TAC_ASSERT( decl.mFormat.mPerElementByteCount == sizeof( float ) );
            TAC_ASSERT( decl.mFormat.mPerElementDataType == Render::GraphicsType::real );
            TAC_ASSERT_INDEX( tri.miTexCoord, wavefrontObj.mTexCoords.size() );
            MemCpy( vertexBytes.data() + decl.mAlignedByteOffset,
                    wavefrontObj.mTexCoords[ tri.miTexCoord ].data(),
                    sizeof( v2 ) );
          }
        }

        for( char c : vertexBytes )
          dstVtxBytes.push_back( c );
      }
    }

    Render::IDevice* renderDevice{ Render::RenderApi::GetRenderDevice() };

    const Render::CreateBufferParams vertexBufferParams
    {
      .mByteCount    { dstVtxBytes.size() },
      .mBytes        { dstVtxBytes.data() },
      .mStride       { stride },
      .mUsage        { Render::Usage::Static },
      .mBinding      { Render::Binding::VertexBuffer },
      .mOptionalName { name },
      .mStackFrame   { TAC_STACK_FRAME },
    };
    TAC_DECL_RET( const Render::BufferHandle vertexBuffer{
       renderDevice->CreateBuffer( vertexBufferParams, errors ) } );

    const int vtxCount{ wavefrontObj.mFaces.size() * 3 };

    const GPUSubMesh subMesh
    {
      .mPrimitiveTopology { Render::PrimitiveTopology::TriangleList },
      .mVertexBuffer      { vertexBuffer },
      .mVertexCount       { vtxCount },
      .mName              { name },
    };

    const GPUMesh gpuMesh
    {
      .mSubMeshes  { subMesh },
      .mVertexDecls{ vertexDeclarations },
    };

    return Mesh
    {
      .mGPUMesh{ gpuMesh },
      .mCPUMesh{ WavefrontObjGetCPUMeshData( wavefrontObj ) },
    };
  }

  static auto WavefrontObjLoadIntoMesh( ModelAssetManager::Params params, Errors& errors ) -> Mesh
  {
    const AssetPathStringView assetPath{ params.mPath };
    dynmc Render::VertexDeclarations vertexDeclarations{ params.mOptVtxDecls };
    const StringView name { assetPath.GetFilename() };
    TAC_DECL_RET( const String bytes{ LoadAssetPath( assetPath, errors ) } );
    const WavefrontObj wavefrontObj { WavefrontObj::Load( bytes.data(), bytes.size() ) };
    if( vertexDeclarations.empty() )
      vertexDeclarations = WavefrontObjVtxDeclCreator::Create( wavefrontObj );

    return WavefrontObjConvertToMesh( name, wavefrontObj, vertexDeclarations, errors );
  }

  void WavefrontObj::Init()
  {
    ModelLoadFunctionRegister( WavefrontObjLoadIntoMesh, ".obj" );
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

