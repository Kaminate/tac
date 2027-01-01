#pragma once

#include "tac-std-lib/error/tac_error_handling.h"
#include "tac-rhi/render3/tac_render_api.h"
#include "tac-win32/tac_win32_com_ptr.h"

#include <dxgiformat.h> // DXGI_FORMAT
#include <dxgi1_6.h> // IDXGIObject, IDXGISwapChain4, IDXGIFactory4, IDXGIAdapter4

namespace Tac::Render
{
  void DXGIInit( Errors& );
  void DXGIUninit();
  auto DXGIFormatFromTexFmt( TexFmt ) -> DXGI_FORMAT;
  auto DXGITypelessFormatFromTexFmt( TexFmt ) -> DXGI_FORMAT; // for a resource whose views have different formats
  auto DXGIFormatForDepthSRV( TexFmt ) -> DXGI_FORMAT;        // reading a depth texture in a shader
  auto DXGIFormatFromVertexAttributeFormat( VertexAttributeFormat ) -> DXGI_FORMAT;
  void DXGISetObjectName( IDXGIObject*, StringView );
  auto DXGIGetObjectName( IDXGIObject* ) -> String;
  auto DXGICallAux( const char*, HRESULT ) -> String;
  auto DXGIGetBestAdapter() -> PCom< IDXGIAdapter4 >;
  void DXGICheckSwapEffect( DXGI_SWAP_EFFECT, Errors& );

  struct DXGISwapChainWrapper
  {
    struct Params
    {
      HWND        mHwnd        {};
      IUnknown*   mDevice      {}; // in dx12 this is a ID3D12CommandQueue
      int         mBufferCount {};
      int         mWidth       {};
      int         mHeight      {};
      DXGI_FORMAT mFmt         { DXGI_FORMAT_R16G16B16A16_FLOAT };
    };

    void Init( Params, Errors& );
    void Resize( v2i, Errors& );
    auto GetIDXGISwapChain() -> IDXGISwapChain4*;
    auto operator ->() -> IDXGISwapChain4*;
    explicit operator bool();

  private:
    PCom< IDXGISwapChain4 > mDXGISwapChain;
    Params                  mParams;
  };


} // namespace Tac::Render

#define TAC_DXGI_CALL( call )                                                                      \
do{                                                                                                \
  const HRESULT hr { call };                                                                       \
  const bool failed { FAILED( hr ) };                                                              \
  TAC_RAISE_ERROR_IF( failed, Tac::Render::DXGICallAux( #call, hr ) );                             \
} while( false )

#define TAC_DXGI_CALL_RET( call )                                                                  \
do{                                                                                                \
  const HRESULT hr { call };                                                                       \
  const bool failed { FAILED( hr ) };                                                              \
  TAC_RAISE_ERROR_IF_RETURN( failed, Tac::Render::DXGICallAux( #call, hr ) );                      \
} while( false )

