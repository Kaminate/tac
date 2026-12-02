#include "tac_texture_asset_manager.h" // self-inc

#include "tac-engine-core/asset/tac_asset.h"
#include "tac-engine-core/job/tac_job_queue.h"
#include "tac-engine-core/settings/tac_settings_root.h"
#include "tac-engine-core/thirdparty/stb/stb_image.h"
#include "tac-rhi/render3/tac_render_api.h"
#include "tac-std-lib/algorithm/tac_algorithm.h"
#include "tac-std-lib/containers/tac_set.h"
#include "tac-std-lib/filesystem/tac_filesystem.h"
#include "tac-std-lib/math/tac_math.h"
#include "tac-std-lib/memory/tac_memory.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h"
#include "tac-std-lib/string/tac_string_util.h"
#include "tac-std-lib/tac_ints.h"

namespace Tac
{

#define TAC_TEST_MIPS_BY_SAVING_TO_DISC()            TAC_IS_DEBUG_MODE() && 0
#define TAC_TEST_MIPS_BY_ASSIGNING_A_COLOR_PER_MIP() TAC_IS_DEBUG_MODE() && 0

  // -----------------------------------------------------------------------------------------------

  static const int sBPP{ 4 }; // Bytes per pixel

  struct Texel
  {
    Texel() = default;
    Texel( u8 r, u8 g, u8 b )
    {
        mRgba[ 0 ] = r;
        mRgba[ 1 ] = g;
        mRgba[ 2 ] = b;
        mRgba[ 3 ] = 255;
    }
    u8 mRgba[ sBPP ]{};
  };

  struct AsyncSubresourceData
  {
    auto GetTexel( int x, int y ) const -> const Texel*;
    auto GetTexel( int x, int y ) dynmc -> dynmc Texel*;
    auto GetTexelIndex( int x, int y ) const -> int;

    int              mPitch {};
    Vector< char >   mBytes {};
  };

  auto AsyncSubresourceData::GetTexel( int x, int y ) const -> const Texel*
  {
    return ( const Texel* )&mBytes[ GetTexelIndex( x, y ) ];
  };

  auto AsyncSubresourceData::GetTexel( int x, int y ) dynmc -> dynmc Texel*
  {
    return ( dynmc Texel* )&mBytes[ GetTexelIndex( x, y ) ];
  };

  auto AsyncSubresourceData::GetTexelIndex( int x, int y ) const -> int
  {
    return x * sBPP + y * mPitch ;
  }

  // -----------------------------------------------------------------------------------------------

  struct TextureLoadJob : public Job
  {
  public:
    struct Params
    {
      AssetPathStringView mFilepath;
    };

    TextureLoadJob( Params );
    auto CreateTexture( Errors& ) -> Render::TextureHandle;
    auto GetTextureSize() const -> v3i;

  protected:
    void Execute( Errors& ) override;

  private:

    auto CreateTexSingle( Errors& ) -> Render::TextureHandle;
    auto CreateTexCubemap( Errors& ) -> Render::TextureHandle;
    void ExecuteTexSingleJob( Errors& );
    auto CalculateMipCount( int, int, SettingsNode ) -> int;
    void ExecuteTexCubemapJob( Errors& );
    void GenerateMip( int );

#if TAC_TEST_MIPS_BY_ASSIGNING_A_COLOR_PER_MIP()
    void TestMipsByAssigningAColorPerMip();
#endif

#if TAC_TEST_MIPS_BY_SAVING_TO_DISC()
    void TestMipsBySavingToDisk();
#endif


    Vector< AsyncSubresourceData > mSubresources {};
    bool                           mIsCubemap    {};
    bool                           mIs_sRGB      {};
    Render::Image                  mImage        {};
    Render::TexFmt                 mTexFmt       { Render::TexFmt::kUnknown };

    //                             for a single texture, this is a file on desk,
    //                             for a cubemap texture, this is a folder containing 6 files
    UTF8Path                       mFilepath     {};
  };

  // -----------------------------------------------------------------------------------------------


  struct LoadedTexture
  {
    Render::TextureHandle           mTextureHandle {};
    Render::IBindlessArray::Binding mBinding       {};
    v3i                             mSize          {};
  };

  struct LoadedTextureMap : public Map< StringID, LoadedTexture >
  {
    auto FindLoadedTexture( AssetPathStringView ) const -> const LoadedTexture*;
    auto GetBindlessArray() const -> Render::IBindlessArray*;
  };

  using LoadingTextureMap = Map< StringID, TextureLoadJob* >;

  // -----------------------------------------------------------------------------------------------

  static LoadingTextureMap       mLoadingTextures;
  static Render::IBindlessArray* sBindlessArray;
  static LoadedTextureMap        mLoadedTextures;

  // Textures whose load failed. Their error is raised once, and they aren't loaded again
  static Set< StringID >         sFailedTextures;

  // -----------------------------------------------------------------------------------------------

  TextureLoadJob::TextureLoadJob( Params params )
  {
    mFilepath = params.mFilepath;
    mIsCubemap = !mFilepath.has_extension();
  }

  auto TextureLoadJob::CreateTexture( Errors& errors ) -> Render::TextureHandle
  {
    return mIsCubemap ? CreateTexCubemap( errors ) : CreateTexSingle( errors );
  }

  auto TextureLoadJob::GetTextureSize() const -> v3i
  {
    return { mImage.mWidth, mImage.mHeight, mImage.mDepth };
  }

  auto TextureLoadJob::CreateTexSingle( Errors& errors ) -> Render::TextureHandle
  {
    const int n{ mSubresources.size() };
    Vector< Render::CreateTextureParams::Subresource > subresources( n );
    for( int i{}; i < n; ++i )
    {
      const AsyncSubresourceData& src{ mSubresources[ i ] };
      const void* bytes{ src.mBytes.data() };
      subresources[ i ] = Render::CreateTextureParams::Subresource
      {
        .mBytes{ bytes },
        .mPitch{ src.mPitch },
      };
    }

    const String name{ mFilepath.filename() };
    Render::IDevice* renderDevice{ Render::RenderApi::GetRenderDevice() };
    return renderDevice->CreateTexture( 
      Render::CreateTextureParams
      {
         .mImage        { mImage },
         .mMipCount     { n },
         .mSubresources { subresources.data(), n },
         .mBinding      { Render::Binding::ShaderResource },
         .mOptionalName { name },
         .mStackFrame   { TAC_STACK_FRAME },
      }, errors );
  }

  auto TextureLoadJob::CreateTexCubemap( Errors& errors ) -> Render::TextureHandle
  {
    Render::CreateTextureParams::Subresource subresources[ 6 ];
    Render::CreateTextureParams::CubemapFaces cubemapFaces;

    // TODO: cubemap mipmaps ( edge filtering )
    mSubresources.resize( 6 );

    for( int iFace{}; iFace < 6; ++iFace )
    {
      const AsyncSubresourceData& faceMip0{ mSubresources[ iFace ] };
      const void* bytes{ faceMip0.mBytes.data() };

      Render::CreateTextureParams::Subresource& subresource{ subresources[ iFace ] };

      subresource = Render::CreateTextureParams::Subresource
      {
        .mBytes{ bytes },
        .mPitch{ faceMip0.mPitch },
      };

      cubemapFaces[ iFace ] = Render::CreateTextureParams::CubemapFace
      {
        .mSubresource{  &subresource  },
      };
    }

    const Render::CreateTextureParams commandData
    { 
      .mImage        { mImage },
      .mCubemapFaces { cubemapFaces },
      .mBinding      { Render::Binding::ShaderResource },
      .mStackFrame   { TAC_STACK_FRAME },
    };

    Render::IDevice* renderDevice{ Render::RenderApi::GetRenderDevice() };
    return renderDevice->CreateTexture( commandData, errors );
  }

  void TextureLoadJob::Execute( Errors& errors )
  {
    if( mIsCubemap )
      ExecuteTexCubemapJob( errors );
    else
      ExecuteTexSingleJob( errors );
  }

  auto TextureLoadJob::CalculateMipCount( int w, int h, SettingsNode settingsNode ) -> int
  {
    int n{ 1 };
    const bool genMips{ settingsNode.GetChild( "gen mips" ).GetValueWithFallback( true ) };
    if( genMips )
    {
      for( ;; )
      {
        w /= 2;
        h /= 2;
        if( !w || !h )
          break;

        n++;
      }
    }

    return n;
  }

  void TextureLoadJob::ExecuteTexSingleJob( Errors& errors )
  {
    TAC_CALL( const String memory{ mFilepath.LoadFilePath( errors ) } );
    const UTF8Path metaPath{
      [ & ]()
      {
        UTF8Path path { mFilepath };
        path += ".meta";
        return path;
      }( ) };

    SettingsRoot settingsRoot;
    TAC_ON_DESTRUCT( settingsRoot.Flush( errors ) );
    TAC_CALL( settingsRoot.Init( metaPath, errors ) );

    SettingsNode settingsNode{ settingsRoot.GetRootNode() };
    mIs_sRGB = settingsNode.GetChild( "is sRGB" ).GetValueWithFallback( true );
    
    int x{};
    int y{};
    int previousChannelCount{};
    const int requiredChannelCount{ sBPP };

    // rgba
    const auto memoryByteCount{ ( int )memory.size() };
    const auto memoryData{ ( const stbi_uc* )memory.data() };
    stbi_uc* loaded{ stbi_load_from_memory( memoryData,
                                             memoryByteCount,
                                             &x,
                                             &y,
                                             &previousChannelCount,
                                             requiredChannelCount ) };
    TAC_RAISE_ERROR_IF( !loaded,
                        String() + "Failed to decode image " + mFilepath
                        + " ( stb_image: " + stbi_failure_reason() + " )" );
    TAC_ON_DESTRUCT( stbi_image_free( loaded ) );

    bool shouldConvertToPremultipliedAlpha{ true };
    if( shouldConvertToPremultipliedAlpha )
    {
      stbi_uc* l{ loaded };
      for( int i{}; i < y; ++i )
      {
        for( int j{}; j < x; ++j )
        {
          u8* r = l++;
          u8* g = l++;
          u8* b = l++;
          u8* a = l++;
          const float percent{ *a / 255.0f };
          *r = ( u8 )( *r * percent );
          *g = ( u8 )( *g * percent );
          *b = ( u8 )( *b * percent );
        }
      }
    }

    const int pitch{ x * sBPP };
    const int imageDataByteCount{ y * pitch };

    mTexFmt = mIs_sRGB ? Render::TexFmt::kRGBA8_unorm_srgb : Render::TexFmt::kRGBA8_unorm;
    mImage = Render::Image
    {
      .mWidth  { x },
      .mHeight { y },
      .mFormat { mTexFmt },
    };

    const int subresourceCount{ CalculateMipCount( x, y, settingsNode ) };
    

    mSubresources.resize( subresourceCount );

    AsyncSubresourceData& mip0{ mSubresources[ 0 ] };
    mip0.mBytes.resize( imageDataByteCount );
    mip0.mPitch = pitch;
    MemCpy( mip0.mBytes.data(), loaded, imageDataByteCount );

    for( int currMip{ 1 }; currMip < subresourceCount; ++currMip )
      GenerateMip( currMip );

#if TAC_TEST_MIPS_BY_SAVING_TO_DISC()
    TestMipsBySavingToDisk();
#endif

#if TAC_TEST_MIPS_BY_ASSIGNING_A_COLOR_PER_MIP()
    TestMipsByAssigningAColorPerMip();
#endif
  }

#if TAC_TEST_MIPS_BY_SAVING_TO_DISC()
  // verify correctness of GenerateMip()
  void TextureLoadJob::TestMipsBySavingToDisk()
  {
    const int nSubRsc{ mSubresources.size() };
    for( int iSubRsc{}; iSubRsc < nSubRsc; ++iSubRsc )
    {
      const AsyncSubresourceData& data{ mSubresources[ iSubRsc ] };
      const int w{ mImage.mWidth >> iSubRsc };
      const int h{ mImage.mHeight >> iSubRsc };

      dynmc String path{ mFilepath.u8string() };
      const int lastDot{ path.find_last_of( "." ) };
      TAC_ASSERT( lastDot != String::npos );
      path = path.substr( 0, lastDot );
      path += ".mip" + ToString( iSubRsc ) + ".deleteme.png";

      const int writeResult{ stbi_write_png( path.data(),
                                              w, h, sBPP, data.mBytes.data(), data.mPitch ) };
      const bool writeSucceeded{ writeResult != 0 };
      TAC_ASSERT( writeSucceeded );
    }
  }
#endif

#if TAC_TEST_MIPS_BY_ASSIGNING_A_COLOR_PER_MIP()
  void TextureLoadJob::TestMipsByAssigningAColorPerMip()
  {

    const Texel colors[ 20 ]
    {
      Texel( 230, 25, 75 ),   // 0 Red
      Texel( 60, 180, 75 ),   // 1 Green
      Texel( 255, 225, 25 ),  // 2 Yellow
      Texel( 0, 130, 200 ),   // 3 Blue
      Texel( 245, 130, 48 ),  // 4 Orange
      Texel( 145, 30, 180 ),  // 5 Purple
      Texel( 70, 240, 240 ),  // 6 Cyan
      Texel( 240, 50, 230 ),  // 7 Magenta
      Texel( 210, 245, 60 ),  // 8 Lime
      Texel( 250, 190, 212 ), // 9 Pink
      Texel( 0, 128, 128 ),   // 10 Teal
      Texel( 220, 190, 255 ), // 11 Lavender
      Texel( 170, 110, 40 ),  // 12 Brown
      Texel( 255, 250, 200 ), // 13 Beige
      Texel( 128, 0, 0 ),     // 14 Maroon
      Texel( 170, 255, 195 ), // 15 Mint
      Texel( 128, 128, 0 ),   // 16 Olive
      Texel( 255, 215, 180 ), // 17 Apricot
      Texel( 0, 0, 128 ),     // 18 Navy
      Texel( 128, 128, 128 ), // 19 Grey
    };

    const int n{ mSubresources.size() };
    for( int i{}; i < n; ++i )
    {
      int w{ mImage.mWidth >> i };
      int h{ mImage.mHeight >> i };
      AsyncSubresourceData& mip{ mSubresources[ i ] };
      void* data{ mip.mBytes.data() };
      const Texel& color{ colors[ i ] };
      for( int r{}; r < h; ++r )
      {
        for( int c{}; c < w; ++c )
        {
          *mip.GetTexel( c, r ) = color;
          //MemCpy( ( char* )data + r * mip.mPitch + c * sBPP, color.mBytes, sBPP );
        }
      }
    }
  }
#endif

  void TextureLoadJob::GenerateMip( int currMip )
  {
    const int prevMip{ currMip - 1 };
    //const int prevW{ mImage.mWidth >> prevMip };
    //const int prevH{ mImage.mHeight >> prevMip };
    const AsyncSubresourceData& prevData{ mSubresources[ prevMip ] };

    const int currW{ mImage.mWidth >> currMip };
    const int currH{ mImage.mHeight >> currMip };
    const int currPitch{ currW * 4 };
    AsyncSubresourceData& currData{ mSubresources[ currMip ] };

    currData.mPitch = currPitch;
    currData.mBytes.resize( currPitch * currH );

    for( int currY{}; currY < currH; ++currY )
    {
      for( int currX{}; currX < currW; ++currX )
      {
        const int prevXL{ currX * 2 };
        const int prevXR{ currX * 2 + 1 };
        const int prevYT{ currY * 2 };
        const int prevYB{ currY * 2 + 1 };
        Texel prevTL{ *prevData.GetTexel( prevXL, prevYT ) };
        Texel prevTR{ *prevData.GetTexel( prevXR, prevYT ) };
        Texel prevBL{ *prevData.GetTexel( prevXL, prevYB ) };
        Texel prevBR{ *prevData.GetTexel( prevXR, prevYB ) };

        Texel* currTexel{ currData.GetTexel( currX, currY ) };

        for( int iChannel{}; iChannel < sBPP; ++iChannel )
        {
          if( const bool isAlpha{ iChannel == 3 }; mIs_sRGB && !isAlpha )
          {
            const float prevFilteredLinear
            {
              0.25f * Pow( prevTL.mRgba[ iChannel ] / 255.0f, 2.2f ) +
              0.25f * Pow( prevTR.mRgba[ iChannel ] / 255.0f, 2.2f ) +
              0.25f * Pow( prevBL.mRgba[ iChannel ] / 255.0f, 2.2f ) +
              0.25f * Pow( prevBR.mRgba[ iChannel ] / 255.0f, 2.2f )
            };

            currTexel->mRgba[ iChannel ] = u8( Pow( prevFilteredLinear, 1 / 2.2f ) * 255 + 0.5f );
          }
          else
          {
            currTexel->mRgba[ iChannel ] = u8( (
               prevTL.mRgba[ iChannel ] +
               prevTR.mRgba[ iChannel ] +
               prevBL.mRgba[ iChannel ] +
               prevBR.mRgba[ iChannel ] + 2 ) / 4 );
          }
        }
      }
    }
  }

  void TextureLoadJob::ExecuteTexCubemapJob( Errors& errors )
  {
    TAC_CALL( UTF8Paths files{
      mFilepath.IterateFiles( UTF8Path::IterateType::Recursive, errors ) } );

    if( files.size() != 6 )
    {
      const String errorMsg{ "found "
      + ToString( files.size() )
      + " textures in "
      + mFilepath };

      TAC_RAISE_ERROR( errorMsg);
    }

    auto TrySortPart = [ & ]( StringView face, int desiredIndex )
    {
      for( int i{}; i < 6; ++i )
      {
        UTF8Path filepath { files[ i ] };
        if( ToLower( filepath ).find( ToLower( face ) ) == String::npos )
          continue;

        Swap( files[ i ], files[ desiredIndex ] );
        break;
      }
    };

    // sort (x, -x, y, -y, z, -z)?
    TrySortPart( "Right", 0 );
    TrySortPart( "Left", 1 );
    TrySortPart( "Top", 2 );
    TrySortPart( "Bottom", 3 );
    TrySortPart( "Front", 4 );
    TrySortPart( "Back", 5 );

    // todo: load hdr cubemaps in rgb16f?
    mTexFmt = Render::TexFmt::kRGBA8_unorm;

    int prevW {};
    int prevH {};
    for( int iFile {}; iFile < 6; ++iFile )
    {
      const UTF8Path& filepath { files[ iFile ] };
      TAC_CALL( const String memory { filepath.LoadFilePath( errors ) });

      int x{};
      int y{};
      int previousChannelCount{};
      const int requiredChannelCount{ sBPP };
      // rgba
      const auto memoryByteCount { ( int )memory.size() };
      const auto memoryData { ( const stbi_uc* )memory.data() };
      stbi_uc* loaded{ stbi_load_from_memory( memoryData,
                                               memoryByteCount,
                                               &x,
                                               &y,
                                               &previousChannelCount,
                                               requiredChannelCount ) };
      TAC_RAISE_ERROR_IF( !loaded,
                          String() + "Failed to decode cubemap face " + filepath
                          + " ( stb_image: " + stbi_failure_reason() + " )" );
      TAC_ON_DESTRUCT
      (
        stbi_image_free( loaded );
        prevW = x;
        prevH = y;
      );

      if( iFile && !( x == prevW && y == prevH ) )
      {
        const UTF8Path& filepathPrev { files[ iFile - 1 ] };
        const String msg{ String()
          + filepath + " (" + ToString( x ) + "x" + ToString( y ) + ")"
          + " has different dimensions from "
          + filepathPrev + "(" + ToString( prevW ) + "x" + ToString( prevH ) + ")" };
        TAC_RAISE_ERROR( msg );
      }

      const int pitch { x * sBPP };
      const int imageDataByteCount { y * pitch };

      AsyncSubresourceData& subresource{ mSubresources[ iFile ] };
      subresource.mPitch = pitch;
      subresource.mBytes.resize( imageDataByteCount );
      MemCpy( subresource.mBytes.data(), loaded, imageDataByteCount );
    }

    mImage = Render::Image
    {
      .mWidth  { prevW },
      .mHeight { prevH },
      .mFormat { mTexFmt },
    };
  }

  // -----------------------------------------------------------------------------------------------

  static auto FindLoadingTexture( const StringID& key ) -> TextureLoadJob*
  {
    auto it{ mLoadingTextures.Find( key ) };
    if( it == mLoadingTextures.end() )
      return nullptr;
    auto& [_, job] { *it};
    return job;
  }


  static void UpdateTextureLoadJob( const AssetPathStringView& key, TextureLoadJob* asyncTexture, Errors& errors )
  {
    if( const JobState status{ asyncTexture->GetStatus() };
        status != JobState::ThreadFinished )
      return;

    const StringID id( key );
    mLoadingTextures.erase( id );
    TAC_ON_DESTRUCT( TAC_DELETE asyncTexture );
    TAC_ON_DESTRUCT( if( errors ) sFailedTextures.insert( id ) );
    TAC_RAISE_ERROR_IF( asyncTexture->mErrors, asyncTexture->mErrors.ToString() );
    TAC_CALL( const Render::TextureHandle texture{ asyncTexture->CreateTexture( errors ) } );
    TAC_ASSERT( sBindlessArray );
    TAC_CALL( const Render::IBindlessArray::Binding binding{
      sBindlessArray->Bind( texture, errors ) } );

    const LoadedTexture loadedTexture
    {
      .mTextureHandle { texture },
      .mBinding       { binding },
      .mSize          { asyncTexture->GetTextureSize() },
    };
    mLoadedTextures[ id ] = loadedTexture;
  }

  static void LoadTextureAux( TextureLoadJob::Params params, Errors& errors )
  {
    if( params.mFilepath.empty() )
      return;

    const StringID id( params.mFilepath );
    if( sFailedTextures.Contains( id ) )
      return;

    if( TextureLoadJob* asyncTexture { FindLoadingTexture( id ) } )
    {
      UpdateTextureLoadJob( params.mFilepath, asyncTexture, errors );
      return;
    }

    TextureLoadJob* asyncTexture{ TAC_NEW TextureLoadJob( params ) };

    mLoadingTextures[ id ] = asyncTexture;
    Job::JobQueuePush( asyncTexture );
  }

  // -----------------------------------------------------------------------------------------------

  void TextureAssetManager::Init()
  {
    TAC_ASSERT( !sBindlessArray );
    Render::IDevice* renderDevice{ Render::RenderApi::GetRenderDevice() };
    const Render::IBindlessArray::Params bindlessArrayParams
    {
      .mHandleType { Render::HandleType::kTexture },
      .mBinding    { Render::Binding::ShaderResource },
    };
    sBindlessArray = renderDevice->CreateBindlessArray( bindlessArrayParams );
    TAC_ASSERT( sBindlessArray );
  }

  void TextureAssetManager::Uninit()
  {
    Render::IDevice* renderDevice{ Render::RenderApi::GetRenderDevice() };
    renderDevice->DestroyBindlessArray( sBindlessArray );
    sBindlessArray = nullptr;
  }

  auto TextureAssetManager::GetTextureSize( AssetPathStringView path, Errors& errors ) -> v3i
  {
    if( const LoadedTexture* loadedTexture{ mLoadedTextures.FindLoadedTexture( path ) };
        loadedTexture && loadedTexture->mTextureHandle.IsValid() )
      return loadedTexture->mSize;

    const TextureLoadJob::Params params{ .mFilepath  { path }, };
    LoadTextureAux( params, errors );
    return {};
  }

  auto TextureAssetManager::GetTexture( const AssetPathStringView textureFilepath, Errors& errors ) -> Render::TextureHandle
  {
    if( const LoadedTexture* loadedTexture{ mLoadedTextures.FindLoadedTexture( textureFilepath ) };
        loadedTexture && loadedTexture->mTextureHandle.IsValid() )
      return loadedTexture->mTextureHandle;

    const TextureLoadJob::Params params{ .mFilepath  { textureFilepath }, };
    LoadTextureAux( params, errors );
    return {};
  }

  auto TextureAssetManager::GetBindlessIndex( const AssetPathStringView textureFilepath, Errors& errors ) -> Render::IBindlessArray::Binding
  {
    if( textureFilepath.empty() )
      return {};

    if( const LoadedTexture * loadedTexture{ mLoadedTextures.FindLoadedTexture( textureFilepath ) } )
      if( loadedTexture->mBinding.IsValid() )
        return loadedTexture->mBinding;

    const TextureLoadJob::Params params { .mFilepath { textureFilepath }, };
    LoadTextureAux( params, errors );
    return {};
  }

  auto TextureAssetManager::GetBindlessArray() -> Render::IBindlessArray* { return sBindlessArray; }

  // -----------------------------------------------------------------------------------------------
   
  auto LoadedTextureMap::FindLoadedTexture( AssetPathStringView asset ) const  -> const LoadedTexture*
  {
    auto it{ Find( asset ) };
    if( it == end() )
      return nullptr;
    auto& [_, texture] { *it};
    return &texture;
  }

  auto LoadedTextureMap::GetBindlessArray() const -> Render::IBindlessArray* { return sBindlessArray; }

  // -----------------------------------------------------------------------------------------------
} // namespace Tac
