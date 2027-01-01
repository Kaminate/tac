#pragma once

#include "tac-win32/tac_win32_com_ptr.h" // PCom
#include "tac-dx/dx12/descriptor/tac_dx12_descriptor.h"
#include "tac-dx/dx12/resource/tac_dx12_resource.h"
#include "tac-std-lib/containers/tac_optional.h"
#include "tac-rhi/render3/tac_render_api.h"

#include <d3d12.h> // D3D12...

namespace Tac::Render
{
  struct DX12Texture
  {
    DX12Resource                mResource    {};
    Binding                     mBinding     { Binding::None };
    TexFmt                      mFormat      { TexFmt::kUnknown };
    String                      mName        {}; // for debugging
    Optional< DX12DescriptorSlot >  mRTV         {};
    Optional< DX12DescriptorSlot >  mDSV         {};
    Optional< DX12DescriptorSlot >  mSRV         {};
    Optional< DX12DescriptorSlot >  mUAV         {};
    Optional< DX12DescriptorSlot >  mBindlessSRV {};
  };

} // namespace Tac::Render
