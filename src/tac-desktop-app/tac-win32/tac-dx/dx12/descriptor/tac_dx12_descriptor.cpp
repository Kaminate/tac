#include "tac_dx12_descriptor.h" // self-inc
#include "tac_dx12_descriptor_heap.h"

namespace Tac::Render
{
  auto DX12DescriptorSlot::GetCPUHandle() const -> D3D12_CPU_DESCRIPTOR_HANDLE
  {
    return mHeap->IndexCPUDescriptorHandle( mIndex );
  }

  bool DX12DescriptorSlot::IsValid() const
  {
    return mHeap;
  }

  // -----------------------------------------------------------------------------------------------

  auto DX12DescriptorRegion::GetCPUHandle( int i ) const -> D3D12_CPU_DESCRIPTOR_HANDLE
  {
    TAC_ASSERT_INDEX( i, mCount );
    return mHeap->IndexCPUDescriptorHandle( mIndex + i );
  }

  auto DX12DescriptorRegion::GetGPUHandle() const -> D3D12_GPU_DESCRIPTOR_HANDLE
  {
    return mHeap->IndexGPUDescriptorHandle( mIndex );
  }

} // namespace Tac::Render

