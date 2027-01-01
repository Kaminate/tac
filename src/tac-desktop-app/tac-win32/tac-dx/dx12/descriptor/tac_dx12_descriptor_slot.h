#pragma once

#include <d3d12.h> // D3D12_DESCRIPTOR_HEAP_TYPE..., ID3D12Device*

namespace Tac::Render
{
  struct DX12DescriptorHeap;

  // A single descriptor in a descriptor heap
  struct DX12DescriptorSlot
  {
    auto GetCPUHandle() const -> D3D12_CPU_DESCRIPTOR_HANDLE;
    bool IsValid() const;

    DX12DescriptorHeap* mOwner {};
    int                 mIndex {};
  };

} // namespace Tac::Render

