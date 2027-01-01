// The DX12DescriptorRing hands out temporary descriptors in a gpu visible DX12DescriptorHeap.
//
// It moves forward through its descriptors, and wraps around at the end. A descriptor is reused
// once the gpu is done with the command list that used it.

#pragma once

#include "tac-dx/dx12/descriptor/tac_dx12_descriptor.h"
#include "tac-dx/dx12/tac_dx12_fence.h"
#include "tac-std-lib/containers/tac_optional.h"
#include "tac-std-lib/containers/tac_vector.h"

namespace Tac::Render
{
  struct DX12DescriptorRing
  {
    void Init( DX12DescriptorRegion );
    auto Alloc( int ) -> DX12DescriptorRegion;
    void SetFence( DX12DescriptorRegion, FenceSignal );

  private:
    struct Entry
    {
      int                     mCount {};
      Optional< FenceSignal > mFence {}; // empty until the command list is executed
    };

    auto Push( int ) -> DX12DescriptorRegion;
    void PopCompleted();

    DX12DescriptorRegion mRegion    {}; // everything the ring can hand out
    Vector< Entry >      mEntries   {}; // indexed by the first descriptor of a region
    int                  mHead      {}; // next descriptor to hand out
    int                  mTail      {}; // oldest descriptor in use
    int                  mUsedCount {};
  };

} // namespace Tac::Render
