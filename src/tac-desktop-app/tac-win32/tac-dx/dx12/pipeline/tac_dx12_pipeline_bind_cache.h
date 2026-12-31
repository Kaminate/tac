// The purpose of this file is to keep track of what resources are
// bound to 
//
// 

#pragma once

#include "tac-dx/dx12/descriptor/tac_dx12_descriptor_allocator.h" // DX12DescriptorRegion
#include "tac-dx/dx12/pipeline/tac_dx12_pipeline_dynamic_array.h"
#include "tac-dx/dx12/program/tac_dx12_program_bind_desc.h"
#include "tac-dx/dx12/tac_dx12_transition_helper.h"
#include "tac-std-lib/containers/tac_vector.h"
#include "tac-rhi/render3/tac_render_api.h"

namespace Tac::Render
{

  struct RootParameterBinding
  {
    RootParameterBinding( const D3D12ProgramBindDesc&, UINT rootParameterIndex );
    void SetResource( ResourceHandle, int );
    void Commit( CommitParams );
    auto GetName() const -> StringView;

  private:
    void CommitRootConstantBuffer( CommitParams );

    // Only one of these is used, depending on BindsAsDescriptorTable()
    PipelineDynamicArray  mPipelineDynamicArray {};
    BufferHandle          mRootConstantBuffer   {};

    D3D12ProgramBindDesc  mProgramBindDesc      {};
    UINT                  mRootParameterIndex   {};
  };

  struct PipelineBindCache : public Vector< RootParameterBinding >
  {
    PipelineBindCache() = default;
    PipelineBindCache( const D3D12ProgramBindDescs& );
  };

} // namespace Tac::Render

