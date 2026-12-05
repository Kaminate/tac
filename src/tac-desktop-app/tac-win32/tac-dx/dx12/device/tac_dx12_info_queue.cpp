#include "tac_dx12_info_queue.h" // self-inc
#include "tac_dx12_debug_layer.h"

#include "tac-dx/dx12/tac_dx12_helper.h"
#include "tac-engine-core/os/tac_os.h"
#include "tac-std-lib/dataprocess/tac_log.h"

namespace Tac::Render
{
  static auto D3D12_MESSAGE_SEVERITY_ToString( D3D12_MESSAGE_SEVERITY Severity ) -> const char*
  {
    switch( Severity )
    {
      case D3D12_MESSAGE_SEVERITY_CORRUPTION: return "Corruption";
      case D3D12_MESSAGE_SEVERITY_ERROR:      return "Error";
      case D3D12_MESSAGE_SEVERITY_WARNING:    return "Warning";
      case D3D12_MESSAGE_SEVERITY_INFO:       return "Info";
      case D3D12_MESSAGE_SEVERITY_MESSAGE:    return "Message";
      default:                                return "???";
    }
  }

  static bool sInfoQueueBreaks{ true };

  void DX12InfoQueue::SetBreaking( bool b )
  {
    sInfoQueueBreaks = b;
  }

  static void MyD3D12MessageFunc( D3D12_MESSAGE_CATEGORY Category,
                                  D3D12_MESSAGE_SEVERITY Severity,
                                  D3D12_MESSAGE_ID ID,
                                  LPCSTR pDescription,
                                  void* pContext )
  {
    TAC_UNUSED_PARAMETER( Category );
    TAC_UNUSED_PARAMETER( Severity );
    TAC_UNUSED_PARAMETER( ID );
    TAC_UNUSED_PARAMETER( pContext );

    // hackity hack hack
    if( pDescription && StringView( pDescription ) == StringView(
      "Process is terminating. "
      "Using simple reporting. "
      "Please call ReportLiveObjects() at runtime for standard reporting." ) )
      return;

    if( pDescription )
      LogApi::LogMessagePrintLine(
        String()
        + D3D12_MESSAGE_SEVERITY_ToString( Severity )
        + ": "
        + pDescription );

    if( sInfoQueueBreaks )
      OS::OSDebugBreak();
  }

  void DX12InfoQueue::Init( const DX12DebugLayer& debugLayer,
                            ID3D12Device* device,
                            Errors& errors )
  {
    if constexpr( kIsDebugMode )
    {

      TAC_ASSERT( debugLayer.IsEnabled() );

      device->QueryInterface( mInfoQueue.iid(), mInfoQueue.ppv() );
      TAC_ASSERT( mInfoQueue );

      // Make the application debug break when bad things happen
      TAC_DX12_CALL( mInfoQueue->SetBreakOnSeverity( D3D12_MESSAGE_SEVERITY_CORRUPTION, TRUE ) );
      TAC_DX12_CALL( mInfoQueue->SetBreakOnSeverity( D3D12_MESSAGE_SEVERITY_ERROR, TRUE ) );
      TAC_DX12_CALL( mInfoQueue->SetBreakOnSeverity( D3D12_MESSAGE_SEVERITY_WARNING, TRUE ) );

      // First available in Windows 10 Release Preview build 20236,
      // But as of 2023-12-11 not available on my machine :(
      if( PCom< ID3D12InfoQueue1 > infoQueue1{ mInfoQueue.QueryInterface< ID3D12InfoQueue1 >() } )
      {
        const D3D12MessageFunc CallbackFunc{ MyD3D12MessageFunc };
        const D3D12_MESSAGE_CALLBACK_FLAGS CallbackFilterFlags{ D3D12_MESSAGE_CALLBACK_FLAG_NONE };
        void* pContext{ this };
        DWORD pCallbackCookie{};
        TAC_DX12_CALL( infoQueue1->RegisterMessageCallback( CallbackFunc,
                                                            CallbackFilterFlags,
                                                            pContext,
                                                            &pCallbackCookie ) );
      }
      else if( kIsDebugMode )
      {
        LogApi::LogMessagePrintLine( "ID3D12InfoQueue1 unavailable, sorry! (it is Windows 11 only)" );
      }
    }
  }
} // namespace Tac::Render
