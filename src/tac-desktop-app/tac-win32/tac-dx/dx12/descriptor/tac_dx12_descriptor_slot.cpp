#include "tac_dx12_descriptor_slot.h" // self-inc
#include "tac_dx12_descriptor_heap.h"

namespace Tac::Render
{
  auto DX12DescriptorSlot::GetCPUHandle() const -> D3D12_CPU_DESCRIPTOR_HANDLE
  {
    return mOwner->IndexCPUDescriptorHandle( mIndex );
  }

  bool DX12DescriptorSlot::IsValid() const
  {
    return mOwner;
  }

} // namespace Tac::Render

