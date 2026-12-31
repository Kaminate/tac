#include "tac_dx12_descriptor_heap.h" // self-inc
#include "tac-dx/dx12/tac_dx12_helper.h"
#include "tac-dx/dx12/descriptor/tac_dx12_descriptor_allocator.h"
#include "tac-dx/dx12/tac_renderer_dx12_ver3.h"

namespace Tac::Render
{
  // -----------------------------------------------------------------------------------------------

  static const int kMaxCPUDescriptorsRTV               { 25 };
  static const int kMaxCPUDescriptorsDSV               { 25 };
  static const int kMaxCPUDescriptorsCBV_SRV_UAV       { 1000 };
  static const int kMaxCPUDescriptorsSampler           { 20 };
  static const int kMaxGPUSlotDescriptorsCBV_SRV_UAV   { 10000 };
  static const int kMaxGPURegionDescriptorsCBV_SRV_UAV { 10000 };
  static const int kMaxGPUSlotDescriptorsSampler       { 0 };
  static const int kMaxGPURegionDescriptorsSampler     { 1000 };

  // -----------------------------------------------------------------------------------------------

  DX12DescriptorHeap::~DX12DescriptorHeap() = default;

  void DX12DescriptorHeap::Init( Params params, Errors& errors )
  {
    DX12Renderer& renderer{ DX12Renderer::sRenderer };
    const D3D12_DESCRIPTOR_HEAP_DESC& desc{ params.mHeapDesc };
    ID3D12Device* device{ renderer.mDevice };
    const StringView name{ params.mName };
    TAC_ASSERT( params.mSlotAllocatorDescriptorCount +
                params.mRegionAllocatorDescriptorCount == ( int )desc.NumDescriptors );

    // https://learn.microsoft.com/en-us/windows/win32/direct3d12/descriptors
    // Descriptors are the primary unit of binding for a single resource in D3D12.

    // https://learn.microsoft.com/en-us/windows/win32/direct3d12/descriptor-heaps
    // A descriptor heap is a collection of contiguous allocations of descriptors,
    // one allocation for every descriptor.
    TAC_DX12_CALL( device->CreateDescriptorHeap(
      &desc,
      mHeap.iid(),
      mHeap.ppv() ) );

    ID3D12DescriptorHeap* pHeap{ mHeap.Get() };
    DX12SetName( pHeap, name );

    mHeapStartCPU = pHeap->GetCPUDescriptorHandleForHeapStart();

    if( desc.Flags & D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE )
      mHeapStartGPU = pHeap->GetGPUDescriptorHandleForHeapStart();

    mDescriptorSize = device->GetDescriptorHandleIncrementSize( desc.Type );
    mDesc = desc;
    mName = params.mName;

    mSlotAllocator.Init( this, params.mSlotAllocatorDescriptorCount );
    if( params.mRegionAllocatorDescriptorCount )
    {
      mRegionAllocator = TAC_NEW DX12DescriptorRegionAllocator;
      mRegionAllocator->Init(
        DX12DescriptorRegionAllocator::Params
        {
          .mDescriptorHeap  { this },
          .mFirstDescriptor { params.mSlotAllocatorDescriptorCount },
          .mDescriptorCount { params.mRegionAllocatorDescriptorCount },
        } );
    }
  }

  auto DX12DescriptorHeap::GetDescriptorCount() const -> UINT
  {
    return mDesc.NumDescriptors;
  }

  auto DX12DescriptorHeap::IndexCPUDescriptorHandle( int i ) const -> D3D12_CPU_DESCRIPTOR_HANDLE
  {
    TAC_ASSERT_INDEX( i, GetDescriptorCount() );
    return { mHeapStartCPU.ptr + i * mDescriptorSize };
  }

  auto DX12DescriptorHeap::GetDescriptorSize() const -> UINT
  {
    return mDescriptorSize;
  }

  // This function call is used for the following ID3D12GraphicsCommandList:: functions
  // ::ClearUnorderedAccessViewFloat
  // ::ClearUnorderedAccessViewUint
  // ::SetComputeRootDescriptorTable
  // ::SetGraphicsRootDescriptorTable
  auto DX12DescriptorHeap::IndexGPUDescriptorHandle( int i ) const -> D3D12_GPU_DESCRIPTOR_HANDLE
  {
    TAC_ASSERT_INDEX( i, GetDescriptorCount() );
    TAC_ASSERT( mDesc.Flags & D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE );

    return { mHeapStartGPU.ptr + i * mDescriptorSize };
  }

  auto DX12DescriptorHeap::GetID3D12DescriptorHeap()->ID3D12DescriptorHeap*
  {
    return mHeap.Get();
  }

  auto DX12DescriptorHeap::GetType() const -> D3D12_DESCRIPTOR_HEAP_TYPE
  {
    return mDesc.Type;
  }

  auto DX12DescriptorHeap::GetName() -> StringView
  {
    return mName;
  }

  auto DX12DescriptorHeap::GetRegionAllocator() -> DX12DescriptorRegionAllocator* { return mRegionAllocator; }

  auto DX12DescriptorHeap::GetSlotAllocator() -> DX12DescriptorSlotAllocator* { return &mSlotAllocator; }

  // -----------------------------------------------------------------------------------------------

  void DX12DescriptorHeapMgr::InitCPUHeap( D3D12_DESCRIPTOR_HEAP_TYPE type,
                                           int descriptorCount,
                                           StringView name,
                                           Errors& errors )
  {
    const D3D12_DESCRIPTOR_HEAP_DESC desc
    {
      .Type           { type },
      .NumDescriptors { ( UINT )descriptorCount },
      .Flags          {},
      .NodeMask       {},
    };
    const DX12DescriptorHeap::Params params
    {
      .mHeapDesc                     { desc },
      .mSlotAllocatorDescriptorCount { descriptorCount },
      .mName                         { name },
    };
    DX12DescriptorHeap& heap{ mCPUHeaps[ type ] };
    TAC_CALL( heap.Init( params, errors ) );
  }

  void DX12DescriptorHeapMgr::InitGPUHeap( D3D12_DESCRIPTOR_HEAP_TYPE type,
                                           int slotAllocatorDescriptorCount,
                                           int regionAllocatorDescriptorCount,
                                           StringView name,
                                           Errors& errors )
  {
    const D3D12_DESCRIPTOR_HEAP_DESC desc
    {
      .Type           { type },
      .NumDescriptors { ( UINT )( slotAllocatorDescriptorCount + regionAllocatorDescriptorCount ) },
      .Flags          { D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE },
      .NodeMask       {},
    };
    const DX12DescriptorHeap::Params params
    {
      .mHeapDesc                       { desc },
      .mSlotAllocatorDescriptorCount   { slotAllocatorDescriptorCount },
      .mRegionAllocatorDescriptorCount { regionAllocatorDescriptorCount },
      .mName                           { name },
    };
    DX12DescriptorHeap& heap{ mGPUHeaps[ type ] };
    TAC_CALL( heap.Init( params, errors ) );
  }

  void DX12DescriptorHeapMgr::InitCPUHeaps( Errors& errors )
  {
    //DX12Renderer& renderer{ DX12Renderer::sRenderer };
    //ID3D12Device* device{ renderer.mDevice };

    TAC_CALL( InitCPUHeap( D3D12_DESCRIPTOR_HEAP_TYPE_RTV,
                           kMaxCPUDescriptorsRTV,
                           "cpu rtv heap",
                           errors ) );

    TAC_CALL( InitCPUHeap( D3D12_DESCRIPTOR_HEAP_TYPE_DSV,
                           kMaxCPUDescriptorsDSV,
                           "cpu dsv heap",
                           errors ) );

    TAC_CALL( InitCPUHeap( D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV,
                           kMaxCPUDescriptorsCBV_SRV_UAV,
                           "cpu cbv_srv_uav heap",
                           errors ) );

    TAC_CALL( InitCPUHeap( D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER,
                           kMaxCPUDescriptorsSampler,
                           "cpu sampler heap",
                           errors ) );

  }

  void DX12DescriptorHeapMgr::InitGPUHeaps( Errors& errors )
  {
    //DX12Renderer& renderer{ DX12Renderer::sRenderer };
    //ID3D12Device* device{ renderer.mDevice };
    TAC_CALL( InitGPUHeap( D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV,
                           kMaxGPUSlotDescriptorsCBV_SRV_UAV,
                           kMaxGPURegionDescriptorsCBV_SRV_UAV,
                           "gpu_resources",
                           errors ) );

    TAC_CALL( InitGPUHeap( D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER,
                           kMaxGPUSlotDescriptorsSampler,
                           kMaxGPURegionDescriptorsSampler,
                           "gpu_samplers",
                           errors ) );
  }

  void DX12DescriptorHeapMgr::Init( Errors& errors )
  {
    TAC_CALL( InitCPUHeaps( errors ) );
    TAC_CALL( InitGPUHeaps( errors ) );
  }

  void DX12DescriptorHeapMgr::Bind( ID3D12GraphicsCommandList* commandList )
  {
    DX12DescriptorHeap& gpuResourceHeap{ mGPUHeaps[ D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV ] };
    DX12DescriptorHeap& gpuSamplerHeap{ mGPUHeaps[ D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER ] };
    ID3D12DescriptorHeap* gpuResourceHeapPtr{ gpuResourceHeap.GetID3D12DescriptorHeap() };
    ID3D12DescriptorHeap* gpuSamplerHeapPtr{ gpuSamplerHeap.GetID3D12DescriptorHeap() };
    const Array descHeaps
    {
      gpuResourceHeapPtr,
      gpuSamplerHeapPtr,
    };
    commandList->SetDescriptorHeaps( ( UINT )descHeaps.size(), descHeaps.data() );
  }

  // -----------------------------------------------------------------------------------------------

  void DX12DescriptorSlotAllocator::Init( DX12DescriptorHeap* owner, UINT numDescriptors )
  {
    mOwner = owner;
    mNumDescriptors = numDescriptors;
    mDebugNames.resize( numDescriptors );
  }

  auto DX12DescriptorSlotAllocator::Allocate( StringView debugName ) -> DX12Descriptor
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
    return DX12Descriptor
    {
      .mOwner { mOwner },
      .mIndex { i },
      .mCount { 1 },
    };
  }

  void DX12DescriptorSlotAllocator::Free( DX12Descriptor allocation )
  {
    TAC_ASSERT( allocation.mCount == 1 );
    TAC_ASSERT( allocation.mOwner == mOwner );
    mFreeIndexes.push_back( allocation.mIndex );
    mDebugNames[ allocation.mIndex ] = {};
  }

} // namespace Tac::Render

