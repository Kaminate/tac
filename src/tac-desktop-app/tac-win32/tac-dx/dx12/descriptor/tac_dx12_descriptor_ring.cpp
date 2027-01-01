#include "tac_dx12_descriptor_ring.h" // self-inc

#include "tac-dx/dx12/tac_renderer_dx12_ver3.h"

namespace Tac::Render
{
  void DX12DescriptorRing::Init( DX12DescriptorRegion region )
  {
    mRegion = region;
    mEntries.resize( region.mCount );
  }

  auto DX12DescriptorRing::Alloc( int count ) -> DX12DescriptorRegion
  {
    TAC_ASSERT( count > 0 );
    PopCompleted();

    // A region can't wrap around, so skip the descriptors left at the end
    const int remaining{ mEntries.size() - mHead };
    if( count > remaining )
      SetFence( Push( remaining ), {} );

    return Push( count );
  }

  void DX12DescriptorRing::SetFence( DX12DescriptorRegion region, FenceSignal fenceSignal )
  {
    TAC_ASSERT( region.mHeap == mRegion.mHeap );
    mEntries[ region.mIndex - mRegion.mIndex ].mFence = fenceSignal;
  }

  auto DX12DescriptorRing::Push( int count ) -> DX12DescriptorRegion
  {
    TAC_ASSERT_MSG( mUsedCount + count <= mEntries.size(), "Out of temporary gpu descriptors" );
    TAC_ASSERT( mHead + count <= mEntries.size() );

    const DX12DescriptorRegion region
    {
      .mHeap  { mRegion.mHeap },
      .mIndex { mRegion.mIndex + mHead },
      .mCount { count },
    };
    mEntries[ mHead ] = Entry{ .mCount { count } };
    mHead = ( mHead + count ) % mEntries.size();
    mUsedCount += count;
    return region;
  }

  void DX12DescriptorRing::PopCompleted()
  {
    DX12CommandQueue& commandQueue{ DX12Renderer::sRenderer.mCommandQueue };
    while( mUsedCount )
    {
      const Entry& entry{ mEntries[ mTail ] };
      if( !entry.mFence.HasValue() || !commandQueue.IsFenceComplete( entry.mFence.GetValue() ) )
        return;

      mTail = ( mTail + entry.mCount ) % mEntries.size();
      mUsedCount -= entry.mCount;
    }
  }

} // namespace Tac::Render
