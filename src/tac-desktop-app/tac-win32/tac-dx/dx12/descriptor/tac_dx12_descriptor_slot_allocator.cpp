#include "tac_dx12_descriptor_slot_allocator.h" // self-inc

namespace Tac::Render
{
  void DX12DescriptorSlotAllocator::Init( DX12DescriptorHeap* owner, UINT numDescriptors )
  {
    mOwner = owner;
    mNumDescriptors = numDescriptors;
    mDebugNames.resize( numDescriptors );
  }

  auto DX12DescriptorSlotAllocator::Allocate( StringView debugName ) -> DX12DescriptorSlot
  {
    TAC_ASSERT( !debugName.empty() && debugName[ 0 ] != ' ' );
    dynmc int i{};
    if( mFreeIndexes.empty() )
    {
      TAC_ASSERT( mUsedIndexCount < ( int )mNumDescriptors );
      i = mUsedIndexCount++;
    }
    else
    {
      i = mFreeIndexes.back();
      mFreeIndexes.pop_back();
    }

    mDebugNames[ i ] = debugName;
    return DX12DescriptorSlot
    {
      .mHeap  { mOwner },
      .mIndex { i },
    };
  }

  void DX12DescriptorSlotAllocator::Free( DX12DescriptorSlot allocation )
  {
    TAC_ASSERT( allocation.mHeap == mOwner );
    mFreeIndexes.push_back( allocation.mIndex );
    mDebugNames[ allocation.mIndex ] = {};
  }

} // namespace Tac::Render
