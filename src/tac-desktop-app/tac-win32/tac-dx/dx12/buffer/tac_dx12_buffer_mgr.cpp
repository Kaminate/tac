#include "tac_dx12_buffer_mgr.h" // self-inc

#include "tac-dx/dx12/context/tac_dx12_context.h"
#include "tac-dx/dx12/tac_renderer_dx12_ver3.h"
#include "tac-dx/dx12/context/tac_dx12_context_manager.h"
#include "tac-dx/dx12/descriptor/tac_dx12_descriptor_heap.h"
#include "tac-dx/dx12/tac_dx12_helper.h"
#include "tac-dx/dx12/tac_dx12_transition_helper.h"
#include "tac-dx/dxgi/tac_dxgi.h"

#include "tac-std-lib/dataprocess/tac_log.h"
#include "tac-std-lib/string/tac_short_fixed_string.h"

namespace Tac::Render
{
  static constexpr bool kLogBufferLifetimes{ kIsDebugMode && true };

  static auto GetBufferResourceFlags( Binding binding ) -> D3D12_RESOURCE_FLAGS
  {
    D3D12_RESOURCE_FLAGS ResourceFlags{ D3D12_RESOURCE_FLAG_NONE };

    if( binding & Binding::UnorderedAccess )
      ResourceFlags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;

    return ResourceFlags;
  }

  static auto GetViewFormat( CreateBufferParams params ) -> DXGI_FORMAT
  {
    switch( params.mGpuBufferMode )
    {
      case GpuBufferMode::kFormatted: return DXGIFormatFromTexFmt( params.mGpuBufferFmt );
      case GpuBufferMode::kStructured: return DXGI_FORMAT_UNKNOWN;
      case GpuBufferMode::kByteAddress: return DXGI_FORMAT_R32_TYPELESS;
      default: return DXGI_FORMAT_UNKNOWN;
    }
  }

  struct BufferViewElements
  {
    UINT64 mFirstElement        {};
    UINT   mNumElements         {};
    UINT   mStructureByteStride {};
  };

  static auto GetViewElements( const CreateBufferParams& params,
                               int byteOffset,
                               int byteCount ) -> BufferViewElements
  {
    TAC_ASSERT( params.mGpuBufferMode != GpuBufferMode::kUndefined );

    const int elementByteCount{
      params.mGpuBufferMode == GpuBufferMode::kByteAddress
      ? 4 // due to DXGI_FORMAT_R32_TYPELESS
      : params.mStride };
    TAC_ASSERT( elementByteCount > 0 );
    TAC_ASSERT( byteOffset % elementByteCount == 0 ); // alignment

    // The D3D12_BUFFER_SRV/UAV api pretends the whole resource contains only one type of element,
    // so it offsets by index instead of bytes (because microsoft is stupid).
    return BufferViewElements
    {
      .mFirstElement        { ( UINT64 )( byteOffset / elementByteCount ) },
      .mNumElements         { ( UINT )( byteCount / elementByteCount ) },
      .mStructureByteStride { params.mGpuBufferMode == GpuBufferMode::kStructured
                              ? ( UINT )params.mStride
                              : ( UINT )0 },
    };
  }

  static const char* kDestroyBufferAction{"[destroying_buffer]"};
  static const char* kCreateBufferAction{"[creating_buffer]"};
  static void LogBufferAux( StringView action, BufferHandle h, dynmc DX12Buffer* buffer )
  {
    if( !kLogBufferLifetimes )
      return;

    const auto name{ [ & ]() ->StringView {
      if( !buffer->mCreateParams.mOptionalName.empty() )
        return buffer->mCreateParams.mOptionalName;

      if( buffer->mResource )
        return DX12GetName( buffer->mResource );

      return "<unknown>";
    }( ) };


    const ShortFixedString renderFrameStr{ ShortFixedString::Concat(
      "(render frame: ", ToString( RenderApi::GetCurrentRenderFrameIndex() ), ")" ) };

    const ShortFixedString handleStr{
      ShortFixedString::Concat( "(handle: ", ToString( h.GetIndex() ), ")" ) };

    LogApi::LogMessagePrint( action );
    LogApi::LogMessagePrint( " " );
    LogApi::LogMessagePrint( name );
    LogApi::LogMessagePrint( " " );
    LogApi::LogMessagePrint( handleStr );
    LogApi::LogMessagePrint( renderFrameStr );
    LogApi::LogMessagePrint( "\n" );
  }

  auto DX12BufferMgr::CreateBindings( BindingsParams bindingsParams ) -> DescriptorBindings
  {
    ID3D12Resource* resource{ bindingsParams.mResource };
    const CreateBufferParams& params{ bindingsParams.mCreateParams };
    DX12Renderer& renderer{ DX12Renderer::sRenderer };
    DX12DescriptorHeapMgr& heapMgr{ renderer.mDescriptorHeapMgr };
    DX12DescriptorHeap& heap{ heapMgr.mCPUHeaps[ D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV ] };

    ID3D12Device* mDevice{ renderer.mDevice };
    const Binding binding{ params.mBinding };

    if( binding & Binding::VertexBuffer )
    {
      TAC_ASSERT( params.mStride );
    }

    Optional< DX12DescriptorSlot > srv{ bindingsParams.mOldBindings.mSRV };
    Optional< DX12DescriptorSlot > uav{ bindingsParams.mOldBindings.mUAV };
    Optional< DX12DescriptorSlot > bindlessSRV;

    if( binding & Binding::ShaderResource )
    {
      if( !srv.HasValue() )
        srv = heap.GetSlotAllocator()->Allocate( params.mOptionalName + " srv" );
      const D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor{ srv.GetValue().GetCPUHandle() };

      const BufferViewElements elements{ GetViewElements(
        params, bindingsParams.mByteOffset, bindingsParams.mByteCount ) };

      const D3D12_BUFFER_SRV_FLAGS Flags{
        params.mGpuBufferMode == GpuBufferMode::kByteAddress
        ? D3D12_BUFFER_SRV_FLAG_RAW
        : D3D12_BUFFER_SRV_FLAG_NONE };

      const D3D12_BUFFER_SRV Buffer
      {
        .FirstElement        { elements.mFirstElement },
        .NumElements         { elements.mNumElements },
        .StructureByteStride { elements.mStructureByteStride },
        .Flags               { Flags },
      };

      const DXGI_FORMAT Format{ GetViewFormat( params ) };

      const D3D12_SHADER_RESOURCE_VIEW_DESC Desc
      {
        .Format                  { Format },
        .ViewDimension           { D3D12_SRV_DIMENSION_BUFFER },
        .Shader4ComponentMapping { D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING },
        .Buffer                  { Buffer },
      };

      mDevice->CreateShaderResourceView( resource, &Desc, DestDescriptor );

      if( params.mUsage != Usage::Dynamic )
      {
        DX12DescriptorHeap& gpuHeap{ heapMgr.mGPUHeaps[ D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV ] };
        bindlessSRV = gpuHeap.GetSlotAllocator()->Allocate( params.mOptionalName + " bindless srv" );
        mDevice->CreateShaderResourceView( resource, &Desc, bindlessSRV->GetCPUHandle() );
      }
    }

    if( binding & Binding::UnorderedAccess )
    {
      if( !uav.HasValue() )
        uav = heap.GetSlotAllocator()->Allocate( params.mOptionalName + "uav" );
      const D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor{ uav.GetValue().GetCPUHandle() };

      const BufferViewElements elements{ GetViewElements(
        params, bindingsParams.mByteOffset, bindingsParams.mByteCount ) };

      const D3D12_BUFFER_UAV_FLAGS Flags{
        params.mGpuBufferMode == GpuBufferMode::kByteAddress
        ? D3D12_BUFFER_UAV_FLAG_RAW
        : D3D12_BUFFER_UAV_FLAG_NONE };

      const D3D12_BUFFER_UAV Buffer
      {
        .FirstElement        { elements.mFirstElement },
        .NumElements         { elements.mNumElements },
        .StructureByteStride { elements.mStructureByteStride },
        .Flags               { Flags },
      };

      const D3D12_UNORDERED_ACCESS_VIEW_DESC Desc
      {
        .Format        { GetViewFormat( params ) },
        .ViewDimension { D3D12_UAV_DIMENSION_BUFFER },
        .Buffer        { Buffer },
      };

      mDevice->CreateUnorderedAccessView( resource, nullptr, &Desc, DestDescriptor );
    }

    return DescriptorBindings
    {
      .mSRV         { srv },
      .mUAV         { uav },
      .mBindlessSRV { bindlessSRV },
    };
  }

  auto DX12BufferMgr::CreateDynamicBuffer( CreateBufferParams params, Errors& ) -> BufferHandle
  {
      TAC_ASSERT( params.mUsage == Usage::Dynamic );
      const BufferHandle h{ AllocBufferHandle() };
      DX12Buffer& buffer{ mBuffers[ h.GetIndex() ] };
      buffer = DX12Buffer{ .mCreateParams { params }, };
      LogBufferAux( kCreateBufferAction, h, &buffer );

      return h;
  }

  auto DX12BufferMgr::CreateNonDynamicBuffer( CreateBufferParams params, Errors& errors) -> BufferHandle
  {
    TAC_ASSERT( params.mUsage != Usage::Dynamic );
    TAC_ASSERT( params.mByteCount );
    const int byteCount{ params.mByteCount };
    const StackFrame sf { params.mStackFrame };

    DX12Renderer& renderer{ DX12Renderer::sRenderer };
    ID3D12Device* mDevice{ renderer.mDevice };
    DX12ContextManager* contextManager{ &renderer.mContextManager };

    const D3D12_HEAP_PROPERTIES HeapProps
    {
      .Type                 { D3D12_HEAP_TYPE_DEFAULT },
      .CPUPageProperty      { D3D12_CPU_PAGE_PROPERTY_UNKNOWN },
      .MemoryPoolPreference { D3D12_MEMORY_POOL_UNKNOWN },
      .CreationNodeMask     { 1 },
      .VisibleNodeMask      { 1 },
    };

    const DXGI_SAMPLE_DESC SampleDesc
    {
      .Count   { 1 },
      .Quality {},
    };

    const D3D12_RESOURCE_FLAGS ResourceFlags{ GetBufferResourceFlags( params.mBinding ) };

    const D3D12_RESOURCE_DESC ResourceDesc
    {
      .Dimension        { D3D12_RESOURCE_DIMENSION_BUFFER },
      .Alignment        {},
      .Width            { ( UINT64 )byteCount },
      .Height           { 1 },
      .DepthOrArraySize { 1 },
      .MipLevels        { 1 },
      .Format           { DXGI_FORMAT_UNKNOWN },
      .SampleDesc       { SampleDesc },
      .Layout           { D3D12_TEXTURE_LAYOUT_ROW_MAJOR },
      .Flags            { ResourceFlags },
    };

    // | Warning: ID3D12Device::CreateCommittedResource2: Ignoring InitialState
    // | D3D12_RESOURCE_STATE_COPY_DEST. Buffers are effectively created in state
    // | D3D12_RESOURCE_STATE_COMMON.
    // v Not COPY_DEST, even if there are params.mBytes to copy
    const D3D12_RESOURCE_STATES initialResourceStates{ D3D12_RESOURCE_STATE_COMMON };

    ID3D12Device* device{ mDevice };

    PCom< ID3D12Resource > committedResource;
    TAC_DX12_CALL_RET( device->CreateCommittedResource(
      &HeapProps,
      D3D12_HEAP_FLAG_NONE,
      &ResourceDesc,
      initialResourceStates,
      nullptr,
      committedResource.iid(),
      committedResource.ppv() ) );

    DX12Resource buffer( committedResource, ResourceDesc, initialResourceStates );

    ID3D12Resource* resource{ buffer.Get() };

    TAC_DECL_RET( DX12Context* context{ contextManager->GetContext( errors ) } );
    IContext::Scope contextScope{ context };
    ID3D12GraphicsCommandList* commandList{ context->GetCommandList() };

    if( params.mBytes )
    {
      DX12TransitionHelper transitionHelper;
      transitionHelper.Append(
        DX12TransitionHelper::Params
        {
          .mResource    { &buffer },
          .mStateAfter  { D3D12_RESOURCE_STATE_COPY_DEST },
        } );
      transitionHelper.ResourceBarrier( commandList );

      TAC_DECL_RET( const DX12UploadAllocator::DynAlloc allocation{
        context->GetUploadAllocator()->Allocate( byteCount, errors ) } );

      void* dst{ ( char* )allocation.mPageCPUAddr + allocation.mResourceOffest };
      MemCpy( dst, params.mBytes, params.mByteCount );

      const UINT64 dstResourceOffset{};
      commandList->CopyBufferRegion( resource,
                                     dstResourceOffset,
                                     allocation.GetResource().Get(), //allocation.mResource,
                                     allocation.mResourceOffest,
                                     params.mByteCount );
    }

    const DescriptorBindings descriptorBindings{ CreateBindings(
      BindingsParams
      {
        .mResource     { resource },
        .mByteCount    { byteCount },
        .mCreateParams { params },
      } ) };

    const BufferHandle h{ AllocBufferHandle() };
    const int i { h.GetIndex() };

    DX12NameHelper
    {
      .mName          { params.mOptionalName },
      .mStackFrame    { params.mStackFrame },
      .mHandle        { h },
    }.NameObject( resource );

    // Transition to the intended usage for context root signature binding
    TransitionToReadStates( params.mBinding, &buffer, commandList );

    // do we context->SetSynchronous() ?
    TAC_CALL_RET( context->Execute( errors ) );

    mBuffers[ i ] = DX12Buffer
    {
      .mResource       { buffer },
      .mGPUVirtualAddr { buffer->GetGPUVirtualAddress() },
      .mSRV            { descriptorBindings.mSRV },
      .mUAV            { descriptorBindings.mUAV },
      .mBindlessSRV    { descriptorBindings.mBindlessSRV },
      .mCreateParams   { params },
    };

    LogBufferAux( kCreateBufferAction, h, &mBuffers[ i ] );

    return h;
  }

  auto DX12BufferMgr::CreateBuffer( CreateBufferParams params, Errors& errors ) -> BufferHandle
  {
    return params.mUsage == Usage::Dynamic
      ? CreateDynamicBuffer( params, errors )
      : CreateNonDynamicBuffer( params, errors );
  }

  auto DX12BufferMgr::FindBuffer( BufferHandle h ) -> DX12Buffer*
  {
    return h.IsValid() ? &mBuffers[ h.GetIndex() ] : nullptr;
  }

  void DX12BufferMgr::RequireState( DX12Buffer* buffer,
                                    D3D12_RESOURCE_STATES state,
                                    DX12TransitionHelper* transitionHelper )
  {
    if( buffer->IsUploadHeap() )
    {
      TAC_ASSERT_MSG( ( D3D12_RESOURCE_STATE_GENERIC_READ & state ) == state,
                      "Upload heap buffers must stay in GENERIC_READ" );
      return;
    }

    if( ( buffer->mResource.GetState() & state ) == state )
      return;

    transitionHelper->Append(
      DX12TransitionHelper::Params
      {
        .mResource   { &buffer->mResource },
        .mStateAfter { state },
      } );
  }

  void DX12BufferMgr::TransitionToReadStates( Binding binding,
                                              DX12Resource* resource,
                                              ID3D12GraphicsCommandList* commandList )
  {
      TAC_ASSERT_MSG( !( binding & ( Binding::RenderTarget | Binding::DepthStencil ) ),
                      "That's for textures, not buffers" );

      D3D12_RESOURCE_STATES usageFromBinding{ D3D12_RESOURCE_STATE_COMMON };

      if( binding & Binding::ShaderResource )
        usageFromBinding |= D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE;

      if( binding & Binding::ConstantBuffer )
        usageFromBinding |= D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER;

      if( binding & Binding::VertexBuffer )
        usageFromBinding |= D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER;
      
      if( binding & Binding::IndexBuffer )
        usageFromBinding |= D3D12_RESOURCE_STATE_INDEX_BUFFER;

      DX12TransitionHelper transitionHelper;
      transitionHelper.Append(
        DX12TransitionHelper::Params
        {
          .mResource    { resource },
          .mStateAfter  { usageFromBinding },
        } );
      transitionHelper.ResourceBarrier( commandList );
  }

  auto DX12BufferMgr::DEBUG_StringifyBuffer( BufferHandle h ) -> String
  {
    const DX12Buffer* buffer{ FindBuffer( h ) };
    if( !buffer )
      return "<invalid buffer>";

    String result;
    const char* separator{ "" };
    auto AppendMsg = [&]( StringView msg )
    {
      result += separator;
      result += msg;
      separator = ", ";
    };

    const StringView displayName{ buffer->mCreateParams.mOptionalName.empty()
      ? "<unnamed>"
      : buffer->mCreateParams.mOptionalName };

    AppendMsg( "Buffer" );
    AppendMsg( "Idx: " + ToString( h.GetIndex() ) );
    AppendMsg( "Name: " + displayName );
    AppendMsg( "Stack Frame: " + buffer->mCreateParams.mStackFrame.Stringify() );
    return result;
  }

  void DX12BufferMgr::UpdateBuffer( BufferHandle h,
                                    Span< const UpdateBufferParams > paramSpan,
                                    DX12Context* context,
                                    Errors& errors )
  {
    TAC_ASSERT( !paramSpan.empty() );
    TAC_ASSERT( h.IsValid() );
    DX12Buffer& buffer{ mBuffers[ h.GetIndex() ] };
    switch( const Usage usage{ buffer.mCreateParams.mUsage } )
    {
    case Usage::Default: UpdateDefaultBuffer( buffer, paramSpan, context, errors ); break;
    case Usage::Dynamic: UpdateDynamicBuffer( buffer, paramSpan, context, errors ); break;
    case Usage::Static:  TAC_ASSERT_CRITICAL( "Static buffers can't be updated" );  break;
    default:             TAC_ASSERT_INVALID_CASE( usage );                          break;
    }
  }

  void DX12BufferMgr::UpdateDefaultBuffer( DX12Buffer& buffer,
                                           Span< const UpdateBufferParams > paramSpan,
                                           DX12Context* context,
                                           Errors& errors )
  {
    ID3D12GraphicsCommandList* commandList{ context->GetCommandList() };

    DX12TransitionHelper transitionHelper;
    RequireState( &buffer, D3D12_RESOURCE_STATE_COPY_DEST, &transitionHelper );
    transitionHelper.ResourceBarrier( commandList );

    for( const UpdateBufferParams& params : paramSpan )
    {
      if( !params.mSrcBytes || params.mSrcByteCount <= 0 )
        continue;

      TAC_ASSERT( params.mDstByteOffset >= 0 );
      TAC_ASSERT( params.mDstByteOffset + params.mSrcByteCount <= buffer.mCreateParams.mByteCount );

      TAC_DECL( const DX12UploadAllocator::DynAlloc allocation{
        context->GetUploadAllocator()->Allocate( params.mSrcByteCount, errors ) } );

      MemCpy( ( char* )allocation.mPageCPUAddr + allocation.mResourceOffest,
              params.mSrcBytes,
              params.mSrcByteCount );

      commandList->CopyBufferRegion( buffer.mResource.Get(),
                                     ( UINT64 )params.mDstByteOffset,
                                     allocation.GetResource().Get(),
                                     allocation.mResourceOffest,
                                     ( UINT64 )params.mSrcByteCount );
    }

    TransitionToReadStates( buffer.mCreateParams.mBinding, &buffer.mResource, commandList );
  }

  void DX12BufferMgr::UpdateDynamicBuffer( DX12Buffer& buffer,
                                           Span< const UpdateBufferParams > paramSpan,
                                           DX12Context* context,
                                           Errors& errors )
  {
    // I guess we're allowing dynamic buffers to have an optional byte count
    dynmc int byteCount{ buffer.mCreateParams.mByteCount };
    if( !byteCount )
      for( const UpdateBufferParams& param : paramSpan )
        byteCount = Max( byteCount, param.mDstByteOffset + param.mSrcByteCount );

    const int unalignedByteCount{ byteCount };
    byteCount = RoundUpToNearestMultiple( byteCount, D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT );
    TAC_ASSERT( byteCount );

    dynmc DX12UploadAllocator* uploadAllocator{ context->GetUploadAllocator() };
    TAC_DECL( const DX12UploadAllocator::DynAlloc allocation{
      uploadAllocator->Allocate( byteCount, errors ) } );

    buffer.mMappedCPUAddr = ( char* )allocation.mPageCPUAddr + allocation.mResourceOffest;
    buffer.mGPUVirtualAddr = allocation.mPageGPUAddr + allocation.mResourceOffest;

    buffer.mResource = allocation.GetResource();

    // The old descriptors can be overwritten, because committing shader variables copies them
    const DescriptorBindings descriptorBindings{ CreateBindings(
      BindingsParams
      {
        .mResource     { buffer.mResource },
        .mByteOffset   { ( int )allocation.mResourceOffest },
        .mByteCount    { unalignedByteCount },
        .mCreateParams { buffer.mCreateParams },
        .mOldBindings  { .mSRV{ buffer.mSRV }, .mUAV{ buffer.mUAV } },
      } ) };
    buffer.mSRV = descriptorBindings.mSRV;
    buffer.mUAV = descriptorBindings.mUAV;

    for( const UpdateBufferParams& params : paramSpan )
    {
      TAC_ASSERT( buffer.mMappedCPUAddr );
      if( !params.mSrcBytes || params.mSrcByteCount <= 0 )
        continue;

      char* dstBytes{ ( char* )buffer.mMappedCPUAddr + params.mDstByteOffset };
      MemCpy( dstBytes, params.mSrcBytes, params.mSrcByteCount );
    }
  }

  void DX12BufferMgr::DestroyBuffer( BufferHandle h )
  {
    if( DX12Buffer* buffer{ FindBuffer( h ) })
    {
      for( const Optional< DX12DescriptorSlot >& optDesc : { buffer->mSRV, buffer->mUAV, buffer->mBindlessSRV } )
        if( optDesc.HasValue() )
          optDesc->mHeap->GetSlotAllocator()->Free( optDesc.GetValue() );

      LogBufferAux( kDestroyBufferAction, h, buffer );
      FreeHandle( h );
      *buffer = {};
    }
  }
} // namespace Tac::Render
