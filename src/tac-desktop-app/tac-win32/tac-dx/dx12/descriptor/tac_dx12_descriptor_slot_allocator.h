// The DX12DescriptorSlotAllocator hands out single descriptors in a DX12DescriptorHeap.
// A descriptor stays in use until it is freed.

#pragma once

#include "tac-dx/dx12/descriptor/tac_dx12_descriptor.h"
#include "tac-std-lib/containers/tac_vector.h"
#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/string/tac_string_view.h"

namespace Tac::Render
{
  struct DX12DescriptorSlotAllocator
  {
    void Init( DX12DescriptorHeap*, UINT );
    auto Allocate( StringView debugName ) -> DX12DescriptorSlot;
    void Free( DX12DescriptorSlot );
  private:
    int                 mUsedIndexCount {};
    Vector< int >       mFreeIndexes    {};
    Vector< String >    mDebugNames     {};
    DX12DescriptorHeap* mOwner          {};
    UINT                mNumDescriptors {};
  };

} // namespace Tac::Render
