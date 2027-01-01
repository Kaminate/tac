#pragma once

#include "tac_dx12_texture.h"
#include "tac-rhi/render3/tac_render_api.h"
#include "tac-dx/dx12/resource/tac_dx12_resource.h"
#include "tac-std-lib/containers/tac_array.h"

#include <d3d12.h>

namespace Tac { struct Errors; }

namespace Tac::Render
{
  struct DX12Context;
  struct DX12ContextManager;
  struct DX12TransitionHelper;
}

namespace Tac::Render
{
  struct DX12TextureMgr
  {
    auto CreateTexture( CreateTextureParams, Errors& ) -> TextureHandle;
    void CreateRenderTargetColor( TextureHandle, PCom< ID3D12Resource >, SwapChainParams, int, Errors& );
    void UpdateTexture( TextureHandle, UpdateTextureParams, DX12Context*, Errors& );
    void DestroyTexture( TextureHandle );
    auto ReadTextureSync( ReadTextureParams, Errors& ) -> ReadTextureOutput;
    auto FindTexture( TextureHandle ) -> DX12Texture*;
    void SetName( TextureHandle, StringView );
    void RequireState( DX12Texture*, D3D12_RESOURCE_STATES, DX12TransitionHelper* );

  private:
    using DX12Textures = Array< DX12Texture, 100 >;

    struct Bindings
    {
      Bindings() = default;
      Bindings( ID3D12Resource*, const CreateTextureParams& );
      Optional< DX12DescriptorSlot > mRTV;
      Optional< DX12DescriptorSlot > mDSV;
      Optional< DX12DescriptorSlot > mSRV;
      Optional< DX12DescriptorSlot > mUAV;
      Optional< DX12DescriptorSlot > mBindlessSRV;
    };

    void UploadTextureData( DX12Resource*, UpdateTextureParams, DX12Context*, Errors& );

    DX12Textures mTextures {};
  };
} // namespace Tac::Render
