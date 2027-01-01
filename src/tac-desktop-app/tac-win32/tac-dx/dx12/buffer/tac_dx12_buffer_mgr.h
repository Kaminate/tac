#pragma once

#include "tac_dx12_buffer.h"
#include "tac-rhi/render3/tac_render_api.h"
#include "tac-std-lib/containers/tac_array.h"

#include <d3d12.h>

namespace Tac { struct Errors; }

namespace Tac::Render { struct DX12Context; struct DX12TransitionHelper; }
namespace Tac::Render
{
  struct DX12BufferMgr
  {
    auto CreateBuffer( CreateBufferParams, Errors& ) -> BufferHandle;

    //           !?! eww
    void UpdateBuffer( BufferHandle,
                       Span< const UpdateBufferParams >,
                       DX12Context*,
                       Errors& );

    void RequireState( DX12Buffer*, D3D12_RESOURCE_STATES, DX12TransitionHelper* );

    auto FindBuffer( BufferHandle ) -> DX12Buffer*;
    void DestroyBuffer( BufferHandle );
    auto DEBUG_StringifyBuffer( BufferHandle )->String;

  private:

    using DX12Buffers = Array< DX12Buffer, 1024 >;

    struct DescriptorBindings
    {
      Optional< DX12DescriptorSlot > mSRV;
      Optional< DX12DescriptorSlot > mUAV;
      Optional< DX12DescriptorSlot > mBindlessSRV;
    };

    struct BindingsParams
    {
      ID3D12Resource*    mResource     {};
      int                mByteOffset   {}; // where the buffer starts within the resource
      int                mByteCount    {};
      CreateBufferParams mCreateParams {};
      DescriptorBindings mOldBindings  {}; // reused if present
    };

    auto CreateDynamicBuffer( CreateBufferParams, Errors& ) -> BufferHandle;
    auto CreateNonDynamicBuffer( CreateBufferParams, Errors& ) -> BufferHandle;
    void UpdateDynamicBuffer( DX12Buffer&, Span< const UpdateBufferParams >, DX12Context*, Errors& );
    void UpdateDefaultBuffer( DX12Buffer&, Span< const UpdateBufferParams >, DX12Context*, Errors& );
    auto CreateBindings( BindingsParams ) -> DescriptorBindings;
    void TransitionToReadStates( Binding, DX12Resource*, ID3D12GraphicsCommandList* );

    DX12Buffers mBuffers{};
  };
} // namespace Tac::Render
