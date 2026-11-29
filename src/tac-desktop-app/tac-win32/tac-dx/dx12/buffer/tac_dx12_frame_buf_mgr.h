#pragma once

#include "tac_dx12_frame_buf.h"
//#include "tac-dx/dx12/tac_renderer_dx12_ver3.h"
#include "tac-rhi/render3/tac_render_api.h"
#include "tac-std-lib/containers/tac_array.h"

#include <d3d12.h>

namespace Tac         { struct Errors; }
namespace Tac::Render { struct DX12DescriptorHeap; struct DX12TextureMgr; }

namespace Tac::Render
{

  struct DX12SwapChainMgr
  {
    auto CreateSwapChain( SwapChainParams, Errors& ) -> SwapChainHandle;
    void            ResizeSwapChain( SwapChainHandle, v2i, Errors& );
    auto            GetSwapChainParams( SwapChainHandle ) -> const SwapChainParams&;
    void            DestroySwapChain( SwapChainHandle );
    auto FindSwapChain( SwapChainHandle ) -> DX12SwapChain*;
    auto GetSwapChainCurrentColor( SwapChainHandle ) -> TextureHandle;
    auto GetSwapChainDepth( SwapChainHandle ) -> TextureHandle;

  private:
    using DX12SwapChains = Array< DX12SwapChain, 100 >;
    auto CreateDepthTexture( v2i, SwapChainParams , Errors& ) -> TextureHandle;
    auto CreateColorTextures( DXGISwapChainWrapper, SwapChainParams, Errors& ) -> DX12SwapChainImages;
    void                NameRTTextures( SwapChainHandle, DX12SwapChainImages, TextureHandle );

    DX12SwapChains      mSwapChains {};
  };
} // namespace Tac::Render
