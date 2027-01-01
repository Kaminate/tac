#include "tac_dx12_texture_mgr.h" // self-inc
#include "tac-dx/dx12/tac_dx12_helper.h"
#include "tac-dx/dx12/descriptor/tac_dx12_descriptor_heap.h"
#include "tac-dx/dx12/context/tac_dx12_context_manager.h"
#include "tac-dx/dx12/tac_dx12_transition_helper.h"
#include "tac-dx/dx12/tac_renderer_dx12_ver3.h"
#include "tac-dx/dxgi/tac_dxgi.h"

namespace Tac::Render
{
  static bool IsPowerOfTwo( u32 n )
  {
    return ( n & ( n - 1 ) ) == 0;
  }

  static auto GetTextureResourceFlags( Binding binding ) -> D3D12_RESOURCE_FLAGS
  {
    D3D12_RESOURCE_FLAGS Flags{};

    if( binding & Binding::RenderTarget )
      Flags |= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;

    if( binding & Binding::DepthStencil )
    {
      Flags |= D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

      if( !( binding & Binding::ShaderResource ) )
        Flags |= D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE;
    }

    if( binding & Binding::UnorderedAccess )
      Flags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;

    return Flags;
  }

  static auto GetImageResourceDesc( CreateTextureParams params ) -> D3D12_RESOURCE_DESC
  {
    TAC_ASSERT( params.mMipCount );
    const Image& image{ params.mImage };
    // A depth texture that is also read by a shader needs a typeless resource,
    // because its DSV and SRV have different formats
    const bool isShaderReadableDepth{ params.mBinding & Binding::DepthStencil &&
                                      params.mBinding & Binding::ShaderResource };
    const DXGI_FORMAT dxgiFmt{ isShaderReadableDepth
      ? DXGITypelessFormatFromTexFmt( image.mFormat )
      : DXGIFormatFromTexFmt( image.mFormat ) };
    const DXGI_SAMPLE_DESC SampleDesc
    {
      .Count   { 1 },
      .Quality {},
    };
    const D3D12_RESOURCE_FLAGS Flags{ GetTextureResourceFlags( params.mBinding ) };
    const D3D12_RESOURCE_DESC textureResourceDesc
    {
      .Dimension        { D3D12_RESOURCE_DIMENSION_TEXTURE2D },
      .Width            { ( UINT64 )image.mWidth  },
      .Height           { ( UINT64 )image.mHeight },
      .DepthOrArraySize { 1 },
      .MipLevels        { ( UINT16 )params.mMipCount },
      .Format           { dxgiFmt },
      .SampleDesc       { SampleDesc },
      .Flags            { Flags },
    };
    return textureResourceDesc;
  }

  static auto GetBindingResourceState( Binding binding ) -> D3D12_RESOURCE_STATES
  {
    switch( binding )
    {
    case Binding::None:            return D3D12_RESOURCE_STATE_COMMON;
    case Binding::ShaderResource:  return D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE;
    case Binding::UnorderedAccess: return D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    case Binding::RenderTarget:    return D3D12_RESOURCE_STATE_RENDER_TARGET;
    case Binding::DepthStencil:    return D3D12_RESOURCE_STATE_DEPTH_WRITE;
    default:
      TAC_ASSERT_CRITICAL( "Not a texture binding" );
      return D3D12_RESOURCE_STATE_COMMON;
    }
  };

  // -----------------------------------------------------------------------------------------------

  struct DX12ClearValue
  {
    DX12ClearValue( CreateTextureParams params )
    {
      if( params.mBinding & Binding::DepthStencil )
        SetClearValue(
          D3D12_CLEAR_VALUE
          {
            .Format       { DXGIFormatFromTexFmt( params.mImage.mFormat ) },
            .DepthStencil { .Depth { 1 } },
          } );

      if( params.mBinding & Binding::RenderTarget )
        SetClearValue(
          D3D12_CLEAR_VALUE
          {
            .Format { DXGIFormatFromTexFmt( params.mImage.mFormat ) },
            .Color  { 0, 0, 0, 1 },
          } );
    }

    D3D12_CLEAR_VALUE* mClearValuePointer{};
  private:

    void SetClearValue( D3D12_CLEAR_VALUE clearValue )
    {
      mClearValue = clearValue;
      mClearValuePointer = &mClearValue;
    }

    D3D12_CLEAR_VALUE mClearValue {};
    bool              mHasValue   {};
  };

  // -----------------------------------------------------------------------------------------------

  struct UploadCalculator
  {
    UploadCalculator( UpdateTextureParams updateTextureParams )
    {
      const int nSubRsc{ updateTextureParams.mSrcSubresource.size() };
      const int imgW{ updateTextureParams.mSrcImage.mWidth };
      const int imgH{ updateTextureParams.mSrcImage.mHeight };
      const int texFmtSize{ GetTexFmtSize( updateTextureParams.mSrcImage.mFormat ) };

      int cumulativeSubRscOffset{};
      for( int iSubRsc{}; iSubRsc < nSubRsc; ++iSubRsc )
      {
        const int subRscW{ imgW >> iSubRsc };
        const int subRscH{ imgH >> iSubRsc };
        const int rowPitch{
          RoundUpToNearestMultiple( subRscW * texFmtSize, D3D12_TEXTURE_DATA_PITCH_ALIGNMENT ) };
        const int subRscByteCount{ rowPitch * subRscH };

        mRowPitches[ iSubRsc ] = rowPitch;
        mCumSubRscOffsets[ iSubRsc ] = cumulativeSubRscOffset;
        cumulativeSubRscOffset +=
          RoundUpToNearestMultiple( subRscByteCount, D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT );
      }

      mTotalSize = cumulativeSubRscOffset;
    }

    auto GetCumulativeSubresourceOffset( int i ) const { return mCumSubRscOffsets[ i ]; }
    auto GetPitch( int i ) const                       { return mRowPitches[i]; }
    auto GetTotalSize() const                          { return mTotalSize; }

  private:
    int mRowPitches[ 20 ]       {};
    int mCumSubRscOffsets[ 20 ] {};
    int mTotalSize              {};
  };

  // -----------------------------------------------------------------------------------------------

  DX12TextureMgr::Bindings::Bindings( ID3D12Resource* pResource, const CreateTextureParams& ctp )
  {
    const Binding binding{ ctp.mBinding };
    const StringView name{ ctp.mOptionalName };
    DX12Renderer& renderer{ DX12Renderer::sRenderer };
    ID3D12Device* mDevice{ renderer.mDevice };
    DX12DescriptorHeapMgr& heapMgr{ renderer.mDescriptorHeapMgr };

    if( binding & Binding::RenderTarget )
    {
      DX12DescriptorHeap& heap{ heapMgr.mCPUHeaps[ D3D12_DESCRIPTOR_HEAP_TYPE_RTV ] };
      mRTV = heap.GetSlotAllocator()->Allocate( name + " rtv");
      const D3D12_CPU_DESCRIPTOR_HANDLE descDescriptor { mRTV->GetCPUHandle() };
      const D3D12_RENDER_TARGET_VIEW_DESC* pRTVDesc{};
      mDevice->CreateRenderTargetView( pResource, pRTVDesc, descDescriptor );
    }

    if( binding & Binding::DepthStencil )
    {
      DX12DescriptorHeap& heap{ heapMgr.mCPUHeaps[ D3D12_DESCRIPTOR_HEAP_TYPE_DSV ] };
      mDSV = heap.GetSlotAllocator()->Allocate( name + " dsv" );
      const D3D12_CPU_DESCRIPTOR_HANDLE descDescriptor { mDSV->GetCPUHandle() };
      const D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc
      {
        .Format        { DXGIFormatFromTexFmt( ctp.mImage.mFormat ) },
        .ViewDimension { D3D12_DSV_DIMENSION_TEXTURE2D },
      };
      mDevice->CreateDepthStencilView( pResource, &dsvDesc, descDescriptor );
    }

    if( binding & Binding::ShaderResource )
    {
      D3D12_SHADER_RESOURCE_VIEW_DESC depthSRVDesc{};
      const D3D12_SHADER_RESOURCE_VIEW_DESC* pSRVDesc{};

      // A depth texture's resource is typeless, so its srv must specify a format
      if( binding & Binding::DepthStencil )
      {
        depthSRVDesc = D3D12_SHADER_RESOURCE_VIEW_DESC
        {
          .Format                  { DXGIFormatForDepthSRV( ctp.mImage.mFormat ) },
          .ViewDimension           { D3D12_SRV_DIMENSION_TEXTURE2D },
          .Shader4ComponentMapping { D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING },
          .Texture2D               { .MipLevels { ( UINT )-1 } },
        };
        pSRVDesc = &depthSRVDesc;
      }

      DX12DescriptorHeap& heap{ heapMgr.mCPUHeaps[ D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV ] };
      mSRV = heap.GetSlotAllocator()->Allocate( name + " srv");
      mDevice->CreateShaderResourceView( pResource, pSRVDesc, mSRV->GetCPUHandle() );

      DX12DescriptorHeap& gpuHeap{ heapMgr.mGPUHeaps[ D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV ] };
      mBindlessSRV = gpuHeap.GetSlotAllocator()->Allocate( name + " bindless srv" );
      mDevice->CreateShaderResourceView( pResource, pSRVDesc, mBindlessSRV->GetCPUHandle() );
    }

    if( binding & Binding::UnorderedAccess )
    {
      DX12DescriptorHeap& heap{ heapMgr.mCPUHeaps[ D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV ] };
      mUAV = heap.GetSlotAllocator()->Allocate( name + " uav");
      const D3D12_CPU_DESCRIPTOR_HANDLE descDescriptor { mUAV->GetCPUHandle() };
      const D3D12_UNORDERED_ACCESS_VIEW_DESC* pUAVDesc{};
      ID3D12Resource* pCounterResource{ nullptr };
      mDevice->CreateUnorderedAccessView( pResource, pCounterResource, pUAVDesc, descDescriptor );
    }
  }

  // -----------------------------------------------------------------------------------------------

  auto DX12TextureMgr::CreateTexture( CreateTextureParams params, Errors& errors ) -> TextureHandle
  {
    DX12ContextManager* mContextManager{ &DX12Renderer::sRenderer.mContextManager};
    const bool hasImageBytes{ !params.mSubresources.empty() };
    const D3D12_RESOURCE_DESC textureResourceDesc{ GetImageResourceDesc( params ) };
    ID3D12Device* mDevice{ DX12Renderer::sRenderer.mDevice };

    const D3D12_RESOURCE_STATES intialResourceStates{ hasImageBytes
        ? D3D12_RESOURCE_STATE_COPY_DEST
        : D3D12_RESOURCE_STATE_COMMON };

    DX12Resource dx12Resource;

    if( params.mUsage == Usage::Default ||
        params.mUsage == Usage::Static )
    {
        const D3D12_HEAP_PROPERTIES heapProps{ .Type { D3D12_HEAP_TYPE_DEFAULT } };
        const DX12ClearValue clearValue( params );

        PCom< ID3D12Resource > resource;
        TAC_DX12_CALL_RET( mDevice->CreateCommittedResource(
          &heapProps,
          D3D12_HEAP_FLAG_NONE,
          &textureResourceDesc,
          intialResourceStates,
          clearValue.mClearValuePointer,
          resource.iid(),
          resource.ppv() ) );

        dx12Resource = DX12Resource( resource, textureResourceDesc, intialResourceStates );
    }

    TAC_DECL_RET( DX12Context* context{ mContextManager->GetContext( errors ) } );
    IContext::Scope contextScope{ context };

    if( hasImageBytes )
    {
      const UpdateTextureParams updateTextureParams
      {
        .mSrcImage            { params.mImage },
        .mSrcSubresource      { params.mSubresources },
        .mDstSubresourceIndex {},
        .mDstPos              {},
      };
      TAC_CALL_RET( UploadTextureData( &dx12Resource, updateTextureParams, context, errors ) );
    }

    const Bindings bindings( dx12Resource, params );

    ID3D12GraphicsCommandList* commandList{ context->GetCommandList() };

    if( const bool isSingleBinding{ IsPowerOfTwo( ( u32 )params.mBinding ) } )
    {
      DX12TransitionHelper transitionHelper;
      transitionHelper.Append(
        DX12TransitionHelper::Params
        {
          .mResource   { &dx12Resource },
          .mStateAfter { GetBindingResourceState( params.mBinding ) },
        } );
      transitionHelper.ResourceBarrier( commandList );
    }

    // do we context->SetSynchronous() ?
    TAC_CALL_RET( context->Execute( errors ) );

    //const D3D12_RESOURCE_DESC resourceDesc{ resource->GetDesc() };

    const TextureHandle h{ AllocTextureHandle() };
    const int iTexture{ h.GetIndex() };

    DX12NameHelper
    {
      .mName          { params.mOptionalName },
      .mStackFrame    { params.mStackFrame },
      .mHandle        { h },
    }.NameObject( dx12Resource );

    mTextures[ iTexture ] = DX12Texture
    {
      .mResource          { dx12Resource },
      .mBinding           { params.mBinding },
      .mFormat            { params.mImage.mFormat },
      .mName              { params.mOptionalName },
      .mRTV               { bindings.mRTV },
      .mDSV               { bindings.mDSV },
      .mSRV               { bindings.mSRV },
      .mUAV               { bindings.mUAV },
      .mBindlessSRV       { bindings.mBindlessSRV },
    };
    return h;
  }

  void DX12TextureMgr::UploadTextureData( DX12Resource* dstRsc,
                                          UpdateTextureParams updateTextureParams,
                                          DX12Context* context,
                                          Errors& errors )
  {
    const CreateTextureParams::Subresources srcSubresources{ updateTextureParams.mSrcSubresource };
    const int nSubRscs{ srcSubresources.size() };
    if( !nSubRscs )
      return;

    const int texFmtSize{ GetTexFmtSize( updateTextureParams.mSrcImage.mFormat ) };

    ID3D12GraphicsCommandList* commandList{ context->GetCommandList() };

    // Resource barrier
    {
      const DX12TransitionHelper::Params transitionParams
      {
        .mResource    { dstRsc },
        .mStateAfter  { D3D12_RESOURCE_STATE_COPY_DEST },
      };
      DX12TransitionHelper transitionHelper;
      transitionHelper.Append( transitionParams );
      transitionHelper.ResourceBarrier( commandList );
    }

    const DXGI_FORMAT srcFmt{ DXGIFormatFromTexFmt( updateTextureParams.mSrcImage.mFormat ) };

    const UploadCalculator uploadCalculator( updateTextureParams );

    const int uploadBytes{
      uploadCalculator.GetTotalSize() + D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT };

    TAC_DECL( const DX12UploadAllocator::DynAlloc upload{
      context->GetUploadAllocator()->Allocate( ( int )uploadBytes, errors ) } );

    MemSet( ( char* )upload.mPageCPUAddr + upload.mResourceOffest, 0, upload.mByteCount );

    const int mip0Offset{ RoundUpToNearestMultiple( ( int )upload.mResourceOffest,
                                                    D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT ) };
    //void* mip0Ptr{ ( char* )upload.mUnoffsetCPUAddr 
    //  + D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT  };

    for( int iSubRsc{}; iSubRsc < nSubRscs; ++iSubRsc )
    {
      const CreateTextureParams::Subresource subRsc{
        updateTextureParams.mSrcSubresource[ iSubRsc ] };

      const int uploadSubRscRowPitch{ uploadCalculator.GetPitch( iSubRsc ) };
      const int uploadSubRscOffset{
        mip0Offset +
        uploadCalculator.GetCumulativeSubresourceOffset( iSubRsc ) };

      const int srcW{ updateTextureParams.mSrcImage.mWidth >> iSubRsc };
      const int srcH{ updateTextureParams.mSrcImage.mHeight >> iSubRsc };

      for( int iRow{}; iRow < srcH; ++iRow )
      {
        char* src{ ( char* )subRsc.mBytes + subRsc.mPitch * iRow };
        char* dst{ ( char* )upload.mPageCPUAddr
          + uploadSubRscOffset
          + uploadSubRscRowPitch * iRow };
        MemCpy( dst, src, srcW * texFmtSize );
      }

      const D3D12_TEXTURE_COPY_LOCATION texCopyDst
      {
        .pResource        { dstRsc->Get() },
        .Type             { D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX },
        .SubresourceIndex { ( UINT )iSubRsc },
      };

      const D3D12_SUBRESOURCE_FOOTPRINT srcSubRscFootprint
      {
        .Format   { srcFmt },
        .Width    { ( UINT )srcW },
        .Height   { ( UINT )srcH },
        .Depth    { 1 },
        .RowPitch { ( UINT )uploadSubRscRowPitch },
      };

      const D3D12_PLACED_SUBRESOURCE_FOOTPRINT srcPlacedSubRscFootprint
      {
        .Offset    { ( UINT64 )uploadSubRscOffset },
        .Footprint { srcSubRscFootprint },
      };

      const D3D12_TEXTURE_COPY_LOCATION texCopySrc
      {
        .pResource       { upload.GetResource().Get() },
        .Type            { D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT },
        .PlacedFootprint { srcPlacedSubRscFootprint },
      };


      const UINT DstX{ ( UINT )updateTextureParams.mDstPos.x };
      const UINT DstY{ ( UINT )updateTextureParams.mDstPos.y };
      const UINT DstZ{};
      commandList->CopyTextureRegion( &texCopyDst, DstX, DstY, DstZ, &texCopySrc, nullptr );
    }
  }


  void DX12TextureMgr::CreateRenderTargetColor( TextureHandle h,
                                                PCom<ID3D12Resource> resource,
                                                SwapChainParams params,
                                                int idx,
                                                Errors& errors )
  {
    TAC_UNUSED_PARAMETER( errors );
    DX12Renderer& renderer{ DX12Renderer::sRenderer };
    ID3D12Device* device{ renderer.mDevice };
    DX12DescriptorHeapMgr& heapMgr{ renderer.mDescriptorHeapMgr };
    DX12DescriptorHeap& heap{ heapMgr.mCPUHeaps[ D3D12_DESCRIPTOR_HEAP_TYPE_RTV ] };
    DX12Texture* texture{ FindTexture( h ) };
    TAC_ASSERT( texture );

    const DX12DescriptorSlot allocation{ heap.GetSlotAllocator()->Allocate( params.mName + " rtcolor " + ToString(idx) ) };
    const D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle{ allocation.GetCPUHandle() };

    ID3D12Resource* pResource{ resource.Get() };
    device->CreateRenderTargetView( pResource, nullptr, cpuHandle );

    const D3D12_RESOURCE_STATES state{ D3D12_RESOURCE_STATE_PRESENT }; // as per spec
    const DX12Resource dx12Resource( resource, resource->GetDesc(), state );

    *texture = DX12Texture
    {
      .mResource { dx12Resource },
      .mFormat   { params.mColorFmt },
      .mRTV      { allocation },
    };
  }

  void DX12TextureMgr::UpdateTexture( TextureHandle h,
                                      UpdateTextureParams updateTextureParams,
                                      DX12Context* context,
                                      Errors& errors )
  {
    DX12Texture* texture{ FindTexture( h ) };
    TAC_ASSERT( texture );
    UploadTextureData( &texture->mResource, updateTextureParams, context, errors );
  }

  void DX12TextureMgr::DestroyTexture( TextureHandle h )
  {
    if( DX12Texture * texture{ FindTexture( h ) } )
    {
      FreeHandle( h );

      Optional< DX12DescriptorSlot > optDescs[]
      {
        texture->mRTV,
        texture->mDSV,
        texture->mUAV,
        texture->mSRV,
        texture->mBindlessSRV,
      };

      for( const Optional< DX12DescriptorSlot >& optDesc : optDescs )
      {
        if( optDesc.HasValue() )
        {
          DX12DescriptorSlot desc{ optDesc.GetValue() };
          desc.mHeap->GetSlotAllocator()->Free( desc );
        }
      }

      *texture = DX12Texture{}; // release the comptr rsc
    }
  }

  auto DX12TextureMgr::ReadTextureSync( ReadTextureParams params, Errors& errors ) -> ReadTextureOutput
  {
    DX12Renderer& renderer{ DX12Renderer::sRenderer };
    ID3D12Device* device{ renderer.mDevice };
    DX12Texture* texture{ FindTexture( params.mTexture ) };
    TAC_ASSERT( texture && texture->mResource.Get() );

    const D3D12_RESOURCE_DESC textureDesc{ texture->mResource->GetDesc() };

    const UINT mip{ ( UINT )params.mMip };
    TAC_RAISE_ERROR_IF_RETURN( mip >= textureDesc.MipLevels, "Texture doesn't have that mip" );

    D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{};
    UINT rowCount{};
    UINT64 rowByteCount{};
    UINT64 totalByteCount{};
    device->GetCopyableFootprints(
      &textureDesc,
      mip,
      1,
      0,
      &footprint,
      &rowCount,
      &rowByteCount,
      &totalByteCount );

    const D3D12_HEAP_PROPERTIES heapProps{ .Type { D3D12_HEAP_TYPE_READBACK } };
    const D3D12_RESOURCE_DESC bufferDesc
    {
      .Dimension        { D3D12_RESOURCE_DIMENSION_BUFFER },
      .Width            { totalByteCount },
      .Height           { 1 },
      .DepthOrArraySize { 1 },
      .MipLevels        { 1 },
      .SampleDesc       { .Count { 1 } },
      .Layout           { D3D12_TEXTURE_LAYOUT_ROW_MAJOR },
    };
    PCom< ID3D12Resource > buffer;
    TAC_DX12_CALL_RET( device->CreateCommittedResource( &heapProps,
                                                        D3D12_HEAP_FLAG_NONE,
                                                        &bufferDesc,
                                                        D3D12_RESOURCE_STATE_COPY_DEST,
                                                        nullptr,
                                                        buffer.iid(),
                                                        buffer.ppv() ) );

    // Copy the texture to the buffer
    {
      TAC_DECL_RET( DX12Context* context{ renderer.mContextManager.GetContext( errors ) } );
      IContext::Scope contextScope{ context };
      ID3D12GraphicsCommandList* commandList{ context->GetCommandList() };
      const D3D12_RESOURCE_STATES oldState{ texture->mResource.GetState() };

      DX12TransitionHelper transitionHelper;
      RequireState( texture, D3D12_RESOURCE_STATE_COPY_SOURCE, &transitionHelper );
      transitionHelper.ResourceBarrier( commandList );

      const D3D12_TEXTURE_COPY_LOCATION dst
      {
        .pResource       { buffer.Get() },
        .Type            { D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT },
        .PlacedFootprint { footprint },
      };
      const D3D12_TEXTURE_COPY_LOCATION src
      {
        .pResource        { texture->mResource.Get() },
        .Type             { D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX },
        .SubresourceIndex { mip },
      };
      commandList->CopyTextureRegion( &dst, 0, 0, 0, &src, nullptr );

      RequireState( texture, oldState, &transitionHelper );
      transitionHelper.ResourceBarrier( commandList );

      context->SetSynchronous();
      TAC_CALL_RET( context->Execute( errors ) );
    }

    ReadTextureOutput output
    {
      .mImage
      {
        .mWidth  { ( int )footprint.Footprint.Width },
        .mHeight { ( int )footprint.Footprint.Height },
        .mDepth  { 1 },
        .mFormat { texture->mFormat },
      },
    };
    output.mBytes.resize( ( int )( rowByteCount * rowCount ) );

    void* mapped{};
    TAC_DX12_CALL_RET( buffer->Map( 0, nullptr, &mapped ) );
    for( UINT iRow{}; iRow < rowCount; ++iRow )
      MemCpy( output.mBytes.data() + iRow * rowByteCount,
              ( const u8* )mapped + iRow * footprint.Footprint.RowPitch,
              ( int )rowByteCount );

    return output;
  }

  auto DX12TextureMgr::FindTexture( TextureHandle h ) -> DX12Texture*
  {
    return h.IsValid() ? &mTextures[ h.GetIndex() ] : nullptr;
  }

  void DX12TextureMgr::RequireState( DX12Texture* texture,
                                     D3D12_RESOURCE_STATES state,
                                     DX12TransitionHelper* transitionHelper )
  {
    transitionHelper->Append(
      DX12TransitionHelper::Params
      {
        .mResource   { &texture->mResource },
        .mStateAfter { state },
      } );
  }

  void DX12TextureMgr::SetName( TextureHandle h, StringView s )
  {
    if( DX12Texture * texture{ FindTexture( h ) } )
      DX12SetName( texture->mResource.Get(), s );
  }
} // namespace Tac::Render
