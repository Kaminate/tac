#include "tac_dx12_tutorial_command_allocator_pool.h" // self-inc

#include "tac_dx12_tutorial_command_queue.h"
#include "tac-dx/dx12/tac_dx12_helper.h" // TAC_DX12_CALL

namespace Tac::Render
{

  void DX12ExampleCommandAllocatorPool::Init( PCom<ID3D12Device > device,
                                         DX12ExampleCommandQueue* commandQueue,
                                         Errors& errors )
    {
      mCommandQueue = commandQueue;
      TAC_DX12_CALL( device.QueryInterface( m_device ) );
    }

  void DX12ExampleCommandAllocatorPool::Retire( PCom< ID3D12CommandAllocator > allocator,
                                 FenceSignal signalVal )
  {
    const Element element
    {
      .mCmdAllocator { allocator },
      .mSignalValue  { signalVal },
    };

    mElements.Push( element );
  }

  auto DX12ExampleCommandAllocatorPool::CreateNewCmdAllocator( Errors& errors ) -> PCom< ID3D12CommandAllocator >
  {
    PCom< ID3D12CommandAllocator > allocator;

    // a command allocator manages storage for cmd lists and bundles
    TAC_ASSERT( m_device );
    TAC_DX12_CALL_RET( m_device->CreateCommandAllocator(
                       D3D12_COMMAND_LIST_TYPE_DIRECT,
                       allocator.iid(),
                       allocator.ppv() ) );

    return allocator;
  }

  auto DX12ExampleCommandAllocatorPool::GetAllocator( Errors& errors ) -> PCom< ID3D12CommandAllocator >
  {
    FenceSignal fenceSignal{ mCommandQueue->GetLastCompletedFenceValue() };
    return GetAllocator( fenceSignal, errors );
  }

  auto DX12ExampleCommandAllocatorPool::GetAllocator(
    FenceSignal signalVal, Errors& errors ) -> PCom< ID3D12CommandAllocator >
  {
    if( PCom< ID3D12CommandAllocator > allocator{ TryReuseAllocator( signalVal ) }  )
      return allocator;

    return CreateNewCmdAllocator(errors);
  }

  auto DX12ExampleCommandAllocatorPool::TryReuseAllocator(
    FenceSignal signalVal ) -> PCom< ID3D12CommandAllocator >
  {
    if( mElements.empty() )
      return {};

    Element& element { mElements.front() };
    if( signalVal < element.mSignalValue )
      return {};

    PCom< ID3D12CommandAllocator > result { element.mCmdAllocator };
    mElements.Pop();
    return result;
  }
} // namespace Tac::Render

