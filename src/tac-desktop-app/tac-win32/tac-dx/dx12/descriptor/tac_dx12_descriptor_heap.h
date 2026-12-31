// This file describes a DX12DescriptorHeap, which wraps ID3D12DescriptorHeap
#pragma once

#include "tac-win32/tac_win32_com_ptr.h" // PCom
#include "tac-std-lib/containers/tac_vector.h"
#include "tac-std-lib/containers/tac_array.h"
#include "tac-std-lib/string/tac_string_view.h"
#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/memory/tac_smart_ptr.h"
#include "tac_dx12_descriptor_heap_allocation.h"

#include <d3d12.h> // D3D12_DESCRIPTOR_HEAP_TYPE..., ID3D12Device*

namespace Tac { struct Errors; }

namespace Tac::Render
{
  struct DX12DescriptorRegionAllocator;
  struct DX12CommandQueue;

  struct DX12DescriptorSlotAllocator
  {
    void Init( DX12DescriptorHeap*, UINT );
    auto Allocate( StringView debugName ) -> DX12Descriptor;
    void Free( DX12Descriptor );
  private:
    int                 mUsedIndexCount {};
    Vector< int >       mFreeIndexes    {};
    Vector< String >    mDebugNames     {};
    DX12DescriptorHeap* mOwner          {};
    UINT                mNumDescriptors {};
  };

  struct DX12DescriptorHeap
  {
    struct Params
    {
      D3D12_DESCRIPTOR_HEAP_DESC mHeapDesc                       {};
      int                        mSlotAllocatorDescriptorCount   {};
      int                        mRegionAllocatorDescriptorCount {};
      StringView                 mName                           {};
    };
    ~DX12DescriptorHeap();
    void Init( Params, Errors& );
    auto GetID3D12DescriptorHeap() -> ID3D12DescriptorHeap*;
    auto GetType() const -> D3D12_DESCRIPTOR_HEAP_TYPE;
    auto GetDescriptorCount() const -> UINT;
    auto IndexCPUDescriptorHandle( int ) const -> D3D12_CPU_DESCRIPTOR_HANDLE;
    auto IndexGPUDescriptorHandle( int ) const -> D3D12_GPU_DESCRIPTOR_HANDLE;
    auto GetDescriptorSize() const -> UINT;
    auto GetRegionAllocator() -> DX12DescriptorRegionAllocator*;
    auto GetSlotAllocator() -> DX12DescriptorSlotAllocator*;
    auto GetName() -> StringView;

  private:

    String                                     mName            {};
    DX12DescriptorSlotAllocator                mSlotAllocator   {};
    UniquePtr< DX12DescriptorRegionAllocator > mRegionAllocator {}; // for temporary gpu allocations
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
                      int regionAllocatorDescriptorCount,
                      StringView,
                      Errors& );
  };
} // namespace Tac::Render

