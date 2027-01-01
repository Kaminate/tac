#include "tac_dx12_pipeline_bind_cache.h" // self-inc

#include "tac-dx/dx12/tac_renderer_dx12_ver3.h"
#include "tac-engine-core/framememory/tac_frame_memory.h"

namespace Tac::Render
{
  // -----------------------------------------------------------------------------------------------

  RootParameterBinding::RootParameterBinding( const D3D12ProgramBindDesc& desc, UINT rootParameterIndex )
    : mProgramBindDesc{ desc }
    , mRootParameterIndex{ rootParameterIndex }
  {
    mPipelineDynamicArray.mProgramBindType = desc.mType;
    TAC_ASSERT_MSG( desc.mBindCount > 0, String()
                    + desc.mName
                    + " is an unbounded array, use ResourceDescriptorHeap instead" );
    mPipelineDynamicArray.mHandleIndexes.resize( desc.mBindCount );
  }

  auto RootParameterBinding::GetName() const -> StringView { return mProgramBindDesc.mName; }

  void RootParameterBinding::SetResource( ResourceHandle h, int i )
  {
    if( mProgramBindDesc.BindsAsDescriptorTable() )
    {
      mPipelineDynamicArray.BindAtIndex( h, i );
    }
    else
    {
      TAC_ASSERT( i == 0 );
      mRootConstantBuffer = h;
    }
  }

  void RootParameterBinding::CommitRootConstantBuffer( CommitParams commitParams )
  {
    TAC_ASSERT( mProgramBindDesc.mType.IsConstantBuffer() );
    TAC_ASSERT_MSG( mRootConstantBuffer.IsValid(), String()
                    + mProgramBindDesc.mType.ToString()
                    + " "
                    + mProgramBindDesc.mName
                    + " is not bound to a resource!" );
    DX12Renderer& renderer{ DX12Renderer::sRenderer };
    DX12BufferMgr* bufferMgr{ &renderer.mBufMgr };
    DX12Buffer* buffer{ bufferMgr->FindBuffer( mRootConstantBuffer ) };
    TAC_ASSERT( buffer );
    const D3D12_GPU_VIRTUAL_ADDRESS gpuVirtualAddress{ buffer->mGPUVirtualAddr };
    TAC_ASSERT( gpuVirtualAddress );
    ID3D12GraphicsCommandList* commandList{ commitParams.mCommandList };

    DX12TransitionHelper transitionHelper;
    bufferMgr->RequireState( buffer, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER, &transitionHelper );
    transitionHelper.ResourceBarrier( commandList );

    if( commitParams.mIsCompute )
      commandList->SetComputeRootConstantBufferView( mRootParameterIndex, gpuVirtualAddress );
    else
      commandList->SetGraphicsRootConstantBufferView( mRootParameterIndex, gpuVirtualAddress );
  }

  void RootParameterBinding::Commit( CommitParams commitParams )
  {
    if( mProgramBindDesc.BindsAsDescriptorTable() )
      mPipelineDynamicArray.Commit( commitParams, mRootParameterIndex );
    else
      CommitRootConstantBuffer( commitParams );
  }

  // -----------------------------------------------------------------------------------------------

  PipelineBindCache::PipelineBindCache( const D3D12ProgramBindDescs& descs )
  {
    for( int i{}; i < descs.size(); ++i )
      push_back( RootParameterBinding( descs[ i ], i ) );
  }

} // namespace Tac::Render

