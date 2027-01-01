#include "tac_dx12_descriptor_heap_allocation.h" // self-inc
#include "tac_dx12_descriptor_heap.h"

namespace Tac::Render
{
  auto DX12Descriptor::GetCPUHandle() const -> D3D12_CPU_DESCRIPTOR_HANDLE
  {
    return mOwner->IndexCPUDescriptorHandle( mIndex );
  }

  bool DX12Descriptor::IsValid() const
  {
    return mOwner;
  }

} // namespace Tac::Render

