// This file describes a DX12DescriptorHeap, which wraps ID3D12DescriptorHeap
#pragma once

#include "tac-win32/tac_win32_com_ptr.h" // PCom
#include "tac-std-lib/containers/tac_array.h"
#include "tac-std-lib/string/tac_string_view.h"
#include "tac-std-lib/string/tac_string.h"
#include "tac_dx12_descriptor.h"
#include "tac_dx12_descriptor_ring.h"
#include "tac_dx12_descriptor_slot_allocator.h"

#include <d3d12.h> // D3D12_DESCRIPTOR_HEAP_TYPE..., ID3D12Device*

namespace Tac { struct Errors; }

namespace Tac::Render
{
  struct DX12DescriptorHeap
  {
    struct Params
    {
      D3D12_DESCRIPTOR_HEAP_DESC mHeapDesc                       {};
      int                        mSlotAllocatorDescriptorCount   {};
      int                        mRingDescriptorCount            {};
      StringView                 mName                           {};
    };
    void Init( Params, Errors& );
    auto GetID3D12DescriptorHeap() -> ID3D12DescriptorHeap*;
    auto GetType() const -> D3D12_DESCRIPTOR_HEAP_TYPE;
    auto GetDescriptorCount() const -> UINT;
    auto IndexCPUDescriptorHandle( int ) const -> D3D12_CPU_DESCRIPTOR_HANDLE;
    auto IndexGPUDescriptorHandle( int ) const -> D3D12_GPU_DESCRIPTOR_HANDLE;
    auto GetDescriptorSize() const -> UINT;
    auto GetRing() -> DX12DescriptorRing*;
    auto GetSlotAllocator() -> DX12DescriptorSlotAllocator*;
    auto GetName() -> StringView;

  private:

    String                                     mName            {};
    DX12DescriptorSlotAllocator                mSlotAllocator   {};
    DX12DescriptorRing                         mRing            {}; // for temporary gpu allocations
    PCom< ID3D12DescriptorHeap >               mHeap            {};
    D3D12_CPU_DESCRIPTOR_HANDLE                mHeapStartCPU    {};
    D3D12_GPU_DESCRIPTOR_HANDLE                mHeapStartGPU    {};
    D3D12_DESCRIPTOR_HEAP_DESC                 mDesc            {};
    UINT                                       mDescriptorSize  {};
  };

  struct DX12DescriptorHeapMgr
  {
    using HeapArray = Array< DX12DescriptorHeap, D3D12_DESCRIPTOR_HEAP_TYPE_NUM_TYPES >;

    void Init( Errors& );
    void Bind( ID3D12GraphicsCommandList* );

    // CPU Heaps (used for creating resources)
    HeapArray mCPUHeaps;

    // GPU Heaps (used for rendering)
    HeapArray mGPUHeaps;

  private:
    void InitCPUHeaps( Errors& );
    void InitGPUHeaps( Errors& );
    void InitCPUHeap( D3D12_DESCRIPTOR_HEAP_TYPE, int, StringView, Errors& );
    void InitGPUHeap( D3D12_DESCRIPTOR_HEAP_TYPE,
                      int slotAllocatorDescriptorCount,
                      int ringDescriptorCount,
                      StringView,
                      Errors& );
  };
} // namespace Tac::Render

