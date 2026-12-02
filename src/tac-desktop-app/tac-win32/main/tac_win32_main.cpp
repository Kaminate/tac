#include "tac_win32_main.h"

#include "tac-desktop-app/desktop_app/tac_desktop_app.h"              // DesktopApp
#include "tac-desktop-app/desktop_app/tac_desktop_app_error_report.h" // DesktopAppErrorReport
#include "tac-dx/dx12/tac_renderer_dx12_ver3.h"                       // DX12Device
#include "tac-std-lib/dataprocess/tac_log.h"                          // LogScope
#include "tac-win32/desktopwindow/tac_win32_desktop_window_manager.h" // Win32WindowManagerInit
#include "tac-win32/input/tac_xinput.h"                               // XInputInit
#include "tac-win32/input/tac_win32_mouse_edge.h"                     // Win32MouseEdgeInit
#include "tac-win32/main/tac_win32_platform.h"                        // Win32Platform
#include "tac-win32/net/tac_net_winsock.h"                            // NetWinsockInit

namespace Tac
{
  static Render::DX12Device sDX12Device;
  static Errors             gInitErrors( Errors::kDebugBreaks );
  static Errors             gUpdateErrors( Errors::kDebugBreaks );
  static Errors             gUninitErrors( Errors::kDebugBreaks );

  static void WinMainInit()
  {
    Errors& errors{ gInitErrors };

    Win32RedirectStdoutVisualStudioOutputWindow();
    Win32EnableDpiAwareness();
    Win32OSInit();
    //TAC_CALL( Win32InitWinsock( errors ) );
    TAC_CALL( Win32InitXInput( errors ) );
    TAC_CALL( Win32WindowManagerInit( errors ) );

    TAC_CALL( sDX12Device.Init( errors ) );
    TAC_CALL( DesktopApp::Init( errors ) );
  }
}

int CALLBACK WinMain( _In_     HINSTANCE hInstance,
                      _In_opt_ HINSTANCE hPrevInstance,
                      _In_     LPSTR lpCmdLine,
                      _In_     int nCmdShow )
{
  using namespace Tac;
  Win32SetStartupParams( hInstance, hPrevInstance, lpCmdLine, nCmdShow );
  TAC_SCOPE_GUARD( LogScope );
  TAC_ON_DESTRUCT( sDX12Device.Uninit() );
  TAC_ON_DESTRUCT(
    DesktopAppErrorReport::Add( "Game Init", &gInitErrors );
    DesktopAppErrorReport::Add( "Game Update", &gUpdateErrors );
    DesktopAppErrorReport::Add( "Game Uninit", &gUninitErrors );
    DesktopAppErrorReport::Report();
  );

  if( WinMainInit(); gInitErrors )
    return -1;

  DesktopApp::Run( gUpdateErrors );
  DesktopApp::Uninit( gUninitErrors );
  return gUpdateErrors || gUninitErrors ? -1 : 0;
}

