#include "tac_dx12_context_manager.h" // self-inc

#include "tac-dx/dx12/tac_dx12_helper.h"
#include "tac-dx/dx12/tac_renderer_dx12_ver3.h"
#include "tac-dx/pix/tac_pix_runtime.h"

#include "tac-std-lib/error/tac_error_handling.h"

namespace Tac::Render
{
  void DX12ContextManager::RetireContext( DX12Context* context )
  {
    mAvailableContexts.push_back( context );
  }

  void DX12ContextManager::Init( Errors& errors )
  {
    TAC_CALL( PixRuntimeApi::Init(errors) );

    DX12Renderer::sRenderer.mDevice->QueryInterface( mDevice.iid(), mDevice.ppv() );
    TAC_ASSERT( mDevice );
  }

  auto DX12ContextManager::GetContext( Errors& errors ) -> DX12Context*
  {
    DX12Context* dx12Context{};

    if( mAvailableContexts.empty() )
    {
      TAC_CALL_RET( PCom< ID3D12GraphicsCommandList > commandList{
        CreateCommandList( errors ) } );

      const DX12Context::Params params
      {
        .mCommandList                  { commandList },
        .mContextManager               { this },
      };

      dx12Context = TAC_NEW DX12Context;
      dx12Context->Init( params );
    }
    else
    {
      dx12Context = mAvailableContexts.back();
      mAvailableContexts.pop_back();
    }

    TAC_CALL_RET( dx12Context->Reset( errors ) );

    return dx12Context;
  }

  auto DX12ContextManager::CreateCommandList( Errors& errors ) -> PCom< ID3D12GraphicsCommandList >
  {
    // Create the command list
    //
    // Note: CreateCommandList1 creates it the command list in a closed state, as opposed to
    //       CreateCommandList, which creates in a open state.
    PCom< ID3D12CommandList > commandList;
    TAC_DX12_CALL_RET( mDevice->CreateCommandList1( 0,
                       D3D12_COMMAND_LIST_TYPE_DIRECT,
                       D3D12_COMMAND_LIST_FLAG_NONE,
                       commandList.iid(),
                       commandList.ppv() ) );
    TAC_ASSERT( commandList );

    ID3D12CommandList* pCommandList{ commandList.Get() };
    DX12SetName( pCommandList, String() + "Cmd List " + Tac::ToString( mCommandListCount++ ) );

    PCom< ID3D12GraphicsCommandList > graphicsList{
      commandList.QueryInterface< ID3D12GraphicsCommandList >() };

    TAC_ASSERT( graphicsList );
    return graphicsList;
  }


} // namespace Tac::Render
