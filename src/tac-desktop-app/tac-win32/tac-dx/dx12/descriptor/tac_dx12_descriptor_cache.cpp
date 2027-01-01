#include "tac_dx12_descriptor_cache.h" // self-inc

#include "tac-dx/dx12/descriptor/tac_dx12_descriptor_heap.h"

namespace Tac::Render
{
  void DX12DescriptorCache::SetFence( FenceSignal fenceSignal )
  {
    for( const DX12DescriptorRegion& gpuDesc : mGPUDescs )
      gpuDesc.mHeap->GetRing()->SetFence( gpuDesc, fenceSignal );

    mGPUDescs.clear();
  }

  void DX12DescriptorCache::AddDescriptorRegion( DX12DescriptorRegion region )
  {
    mGPUDescs.push_back( region );
  }

} // namespace Tac::Render
