#include "tac_example_fluid.h" // self-inc

#include "tac-engine-core/graphics/ui/imgui/tac_imgui.h"
#include "tac-engine-core/window/tac_window_handle.h"
#include "tac-std-lib/math/tac_math.h"


namespace Tac
{
  auto ExampleFluid::Grid::GetIndex( Coord coord ) const -> int
  {
    return coord.mRow * mWidth + coord.mCol;
  }

  ExampleFluid::ExampleFluid()
  {
    mGrid.mWidth = 128;
    mGrid.mHeight = 64;
    mGrid.mSolid.resize( mGrid.mWidth * mGrid.mHeight );
    for( int col{}; col < mGrid.mWidth; ++col )
    {
      mGrid.mSolid[ mGrid.GetIndex( Coord{ .mRow{ 0 }, .mCol{ col } } ) ] = true;
      mGrid.mSolid[ mGrid.GetIndex( Coord{ .mRow{ mGrid.mHeight - 1 }, .mCol{ col } } ) ] = true;
    }

    for( int row{}; row < mGrid.mHeight; ++row )
    {
      mGrid.mSolid[ mGrid.GetIndex( Coord{ .mRow{ row }, .mCol{ 0 } } ) ] = true;
      mGrid.mSolid[ mGrid.GetIndex( Coord{ .mRow{ row }, .mCol{ mGrid.mWidth - 1 } } ) ] = true;
    }

    Errors errors;
 
    Render::IDevice* device{ Render::RenderApi::GetRenderDevice() };
    mSolidBuffer = device->CreateBuffer(
      Render::CreateBufferParams
      {
        .mByteCount     { ( int )( mGrid.mSolid.size() ) },
        .mBytes         { mGrid.mSolid.data() },
        .mStride        { sizeof( bool ) },
        .mUsage         { Render::Usage::Default },
        .mBinding       { Render::Binding::ShaderResource },
        .mCpuAccess     { Render::CPUAccess::Write },
        .mGpuBufferMode { Render::GpuBufferMode::kFormatted },
        .mGpuBufferFmt  { Render::TexFmt::kR8_unorm },
        .mOptionalName  { "ExampleFluid Solid Buffer" },
      }, errors );
    TAC_ASSERT( !errors );

    struct SolidPixel
    {
      SolidPixel() = default;
      SolidPixel(bool solid)
      {
        r = 255 * ( u8 )solid;
        g = 255 * ( u8 )solid;
        b = 255 * ( u8 )solid;
        a = 255 * ( u8 )solid;
      }
      u8 r, g, b, a;
    };
    struct SolidPixels : public Vector< SolidPixel >
    {
      auto CreateTexture( Render::IDevice* device,  const Grid& grid, Errors& errors ) -> Render::TextureHandle
      {
        resize( grid.mSolid.size() );
        for( int i{}; i < grid.mSolid.size(); ++i )
          this->operator[]( i ) = SolidPixel( grid.mSolid[ i ] );

        Render::CreateTextureParams::Subresource solidTextureSubresource
        {
          .mBytes{ data() },
          .mPitch{ grid.mWidth * (int)sizeof( SolidPixel ) },
        };

        Render::Image solidTextureImage
        {
          .mWidth  { grid.mWidth },
          .mHeight { grid.mHeight },
          .mDepth  { 1 },
          .mFormat { Render::TexFmt::kRGBA8_unorm },
        };

        return device->CreateTexture(
          Render::CreateTextureParams
          {
            .mImage        { solidTextureImage },
            .mMipCount     { 1 },
            .mSubresources { solidTextureSubresource },
            .mBinding      { Render::Binding::ShaderResource },// | Render::Binding::UnorderedAccess },
            .mUsage        { Render::Usage::Default },
            .mCpuAccess    { Render::CPUAccess::None },
            .mOptionalName { "ExampleFluid Solid Texture" },
            .mStackFrame   { TAC_STACK_FRAME } ,
        }, errors );
      }
    };

    mSolidTexture = SolidPixels().CreateTexture( device, mGrid , errors );
    TAC_ASSERT( !errors );

  }

  void ExampleFluid::Update( [[maybe_unused]] Errors& errors )
  {
    WindowHandle windowHandle{ ImGuiGetWindowHandle() };

    v2 cursorPos{ ImGuiGetCursorPos() };
    ImGuiRect contentRect{ ImGuiGetContentRect() };
    v2i contentSize{ (int)contentRect.GetWidth(), (int)contentRect.GetHeight() };

    float gridAspect{ ( float )mGrid.mWidth / ( float )mGrid.mHeight };
    float windowAspect{ ( float )contentSize.x / ( float )contentSize.y };

    if( gridAspect > windowAspect ) // Vertical letterbox
    {
      ImGuiSetCursorPos( cursorPos + v2( 0, contentSize.y / 2 - contentSize.x / gridAspect / 2 ) );
      ImGuiImage( mSolidTexture, v2( ( float )contentSize.x, contentSize.x / gridAspect ) );
    }
    else // Horizontal letterbox
    {
      ImGuiSetCursorPos( cursorPos + v2( contentSize.x / 2 - contentSize.y * gridAspect / 2, 0 ) );
      ImGuiImage( mSolidTexture, v2( ( float )contentSize.y * gridAspect, ( float )contentSize.y ) );
    }

  }

} // namespace Tac
