// The DX12DescriptorRegionAllocator manages the descriptor heaps of a DX12DescriptorHeap by
// implementing a memory manangement system of a heap.
//
// Memory is allocated in the form of DX12DescriptorRegionAllocator, which is a DX12DescriptorRegion that
// works with the DX12DescriptorRegionAllocator.
// 
// When a DX12DescriptorRegion SetFence() is called, the memory region is marked as pending free,
// and only becomes truly free when the command queue signals the fence.
//
// Regions of contiguous descriptors are referred to as DX12DescriptorRegionAllocator::RegionDesc,
// and when a region is freed, it merges with adjacent free regions
//
// tl;dr: This file implements a heap for gpu-visible descriptor indexes

#pragma once

#include "tac-dx/dx12/descriptor/tac_dx12_descriptor_heap.h"
#include "tac-dx/dx12/tac_dx12_command_queue.h"

namespace Tac::Render
{
  // Fwd decl for types defined in this file
  struct DX12DescriptorRegion;
  struct DX12DescriptorRegionAllocator;

  struct DX12DescriptorRegionAllocator
  {
    struct Params
    {
      DX12DescriptorHeap* mDescriptorHeap  {};
      int                 mFirstDescriptor {};
      int                 mDescriptorCount {};
    };

    void Init( Params );
    auto Alloc( int ) -> DX12DescriptorRegion;
    void PumpFreeQueue();

  private:

    friend struct DX12DescriptorRegion;
    enum class RegionIndex : int { kNull = -1 };

    struct RegionDesc
    {
      enum State
      {
        kUnknown = 0,
        kAllocated, // Allocated but not used in any command queues
        kFree,
        kPendingFree, // Allocated and used in a command queue
      };

      RegionIndex mLeftIndex        { RegionIndex::kNull };
      RegionIndex mRightIndex       { RegionIndex::kNull };
      int         mDescriptorIndex  {};
      int         mDescriptorCount  {};
      State       mState            { kUnknown };
      FenceSignal mFence            {};

      void PosInsertAfter( RegionDesc*, DX12DescriptorRegionAllocator* );
      void PosRemove( DX12DescriptorRegionAllocator* );

      static auto StateToString( State ) -> StringView;
    };

    void Free( RegionDesc* );
    auto GetIndex( RegionDesc* ) const -> RegionIndex;
    auto GetRegionAtIndex( RegionIndex ) -> RegionDesc*;
    void DebugPrint();
    void DebugTitleBegin( StringView );
    void DebugTitleEnd( StringView );
    auto DebugFreeListString() -> String;
    auto DebugPendingFreeListString() -> String;
    void RemoveFromFreeList( RegionDesc* );

    Vector< RegionDesc >   mRegions          {};
    Vector< RegionIndex >  mFreeNodes        {};
    Vector< RegionIndex >  mPendingFreeNodes {};
    Vector< RegionIndex >  mUnusedNodes      {};
    DX12CommandQueue*      mCommandQueue     {};
    DX12DescriptorHeap*    mOwner            {};
    int                    mPump             {};
  };

  // Owns contiguous descriptors in a descriptor heap
  struct DX12DescriptorRegion
  {
    DX12DescriptorRegion() = default;
    DX12DescriptorRegion( DX12DescriptorRegionAllocator*,
                          DX12DescriptorRegionAllocator::RegionIndex );
    DX12DescriptorRegion( DX12DescriptorRegion&& ) noexcept;
    ~DX12DescriptorRegion();

    auto GetCPUHandle( int ) const -> D3D12_CPU_DESCRIPTOR_HANDLE;
    auto GetGPUHandle() const -> D3D12_GPU_DESCRIPTOR_HANDLE;
    void Free( FenceSignal );

    void operator = ( DX12DescriptorRegion&& ) noexcept;
    void operator = ( const DX12DescriptorRegion& ) = delete;

  private:
    void SwapWith( DX12DescriptorRegion&& );
    DX12DescriptorHeap*                        mOwner           {};
    int                                        mIndex           {};
    int                                        mCount           {};
    DX12DescriptorRegionAllocator*             mRegionAllocator {};
    DX12DescriptorRegionAllocator::RegionIndex mRegionIndex     { DX12DescriptorRegionAllocator::RegionIndex::kNull };
  };

} // namespace Tac::Render

