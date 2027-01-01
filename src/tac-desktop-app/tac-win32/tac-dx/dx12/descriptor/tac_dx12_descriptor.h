#pragma once

#include <d3d12.h> // D3D12_CPU_DESCRIPTOR_HANDLE

namespace Tac::Render
{
  struct DX12DescriptorHeap;

  // A single descriptor in a descriptor heap
  struct DX12DescriptorSlot
  {
    auto GetCPUHandle() const -> D3D12_CPU_DESCRIPTOR_HANDLE;
    bool IsValid() const;

    DX12DescriptorHeap* mHeap  {};
    int                 mIndex {};
  };

  // Contiguous descriptors in a DX12DescriptorHeap
  struct DX12DescriptorRegion
  {
    auto GetCPUHandle( int ) const -> D3D12_CPU_DESCRIPTOR_HANDLE;
    auto GetGPUHandle() const -> D3D12_GPU_DESCRIPTOR_HANDLE;

    DX12DescriptorHeap* mHeap  {};
    int                 mIndex {};
    int                 mCount {};
  };

} // namespace Tac::Render

