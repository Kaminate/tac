#include "tac_win32_desktop_window_manager.h" // self-inc

#include "tac-win32/tac_win32.h"
#include "tac-desktop-app/desktop_event/tac_desktop_event.h"
#include "tac-engine-core/graphics/ui/imgui/tac_imgui.h"
#include "tac-engine-core/platform/tac_platform.h"
#include "tac-engine-core/window/tac_window_backend.h"
#include "tac-engine-core/window/tac_window_handle.h"
#include "tac-std-lib/dataprocess/tac_log.h"
#include "tac-engine-core/os/tac_os.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h"
#include "tac-std-lib/string/tac_string.h"

#undef FindWindow

namespace Tac
{
  static const wchar_t* sClassName               { L"tac" };
  static HWND           sParentHWND              {};
  static WindowHandle   sWindowUnderConstruction {};
  static WindowHandle   sMouseHoveredWindow      {};
  static HCURSOR        sCursor                  { ::LoadCursor( nullptr, IDC_ARROW ) };

  // -----------------------------------------------------------------------------------------------

  static auto GetKey( u8 keyCode ) -> Key
  {
    // List of virtual key codes
    // https://msdn.microsoft.com/en-us/library/windows/desktop/dd375731(v=vs.85).aspx
    switch( keyCode )
    {
      case VK_UP: return Key::UpArrow;
      case VK_LEFT: return Key::LeftArrow;
      case VK_DOWN: return Key::DownArrow;
      case VK_RIGHT: return Key::RightArrow;
      case VK_SPACE: return Key::Spacebar;
      case VK_DELETE: return Key::Delete;
      case VK_BACK: return Key::Backspace;
      case VK_TAB: return Key::Tab;
      case VK_CONTROL: return Key::Modifier;
      case VK_RETURN: return Key::Enter;
      case 'A': return Key::A;
      case 'B': return Key::B;
      case 'C': return Key::C;
      case 'D': return Key::D;
      case 'E': return Key::E;
      case 'F': return Key::F;
      case 'G': return Key::G;
      case 'H': return Key::H;
      case 'I': return Key::I;
      case 'J': return Key::J;
      case 'K': return Key::K;
      case 'L': return Key::L;
      case 'M': return Key::M;
      case 'N': return Key::N;
      case 'O': return Key::O;
      case 'P': return Key::P;
      case 'Q': return Key::Q;
      case 'R': return Key::R;
      case 'S': return Key::S;
      case 'T': return Key::T;
      case 'U': return Key::U;
      case 'V': return Key::V;
      case 'W': return Key::W;
      case 'X': return Key::X;
      case 'Y': return Key::Y;
      case 'Z': return Key::Z;
      case VK_OEM_3: return Key::Backtick;
      case VK_ESCAPE: return Key::Escape;
      case VK_F1: return Key::F1;
      case VK_F2: return Key::F2;
      case VK_F3: return Key::F3;
      case VK_F4: return Key::F4;
      case VK_F5: return Key::F5;
      case VK_F6: return Key::F6;
      case VK_F7: return Key::F7;
      case VK_F8: return Key::F8;
      case VK_F9: return Key::F9;
      case VK_F10: return Key::F10;
      case VK_F11: return Key::F11;
      case VK_F12: return Key::F12;
      default: return Key::Count;
    }
  }

  // This is our WndProc/lpfnWndProc from RegisterClass/Ex
  static auto CALLBACK WindowProc( const HWND hwnd,
                                   const UINT uMsg,
                                   const WPARAM wParam,
                                   const LPARAM lParam ) -> LRESULT
  {
    static bool verboseMouseInWindow{};
    static bool verboseFocus{};
    static bool verboseActivate{};
    static bool verboseCapture{};

    const NativeWindowHandle nativeWindowHandle{ .mPointer{ hwnd } };

    // [ ] Q: wtf is sWindowUnderConstruction???

#if 0 // ???
    const WindowHandle windowHandleFound{ HWNDToWindowHandle( hwnd ) };
    const WindowHandle windowHandle{ windowHandleFound.IsValid()
      ? windowHandleFound
      : sWindowUnderConstruction };
    if( !windowHandle.IsValid() )
    {
      switch( uMsg )
      {
        //case WM_NCACTIVATE: // ??????????????????????
        case WM_NCDESTROY:
          return DefWindowProc( hwnd, uMsg, wParam, lParam );
        default: TAC_ASSERT_INVALID_CASE( uMsg );
      }
    }
#endif

    switch( uMsg )
    {
      case WM_SHOWWINDOW:
      {
        const bool visible{ wParam == TRUE };
        DesktopEventApi::QueueEvent(
          DesktopEventApi::WindowVisibleEvent 
          {
            .mWindowHandle { nativeWindowHandle },
            .mVisible      { visible },
          } );
      } break;
      // Sent as a signal that a window or an application should terminate.
      case WM_CLOSE:
      {
        // should it be like...
        // if( window.allow_alt_f4 )
        //    close window?
        //DesktopEventAssignHandle( WindowHandle, nullptr, 0, 0, 0, 0 );
      } break;

      // Sent when a window is being destroyed
      case WM_DESTROY:
      {
        DesktopEventApi::QueueEvent(
          DesktopEventApi::WindowDestroyEvent
          {
            .mWindowHandle = nativeWindowHandle
          } );
      } break;

      case WM_CREATE:
      {
        //const int i{ windowHandle.GetIndex() };
        //sHWNDs[ i ] = hwnd;
        sWindowUnderConstruction = {};
        auto windowInfo{ ( const CREATESTRUCTW* )lParam };
        TAC_ASSERT( windowInfo->cx && windowInfo->cy );
        DesktopEventApi::QueueEvent(
          DesktopEventApi::WindowCreateEvent
          {
              .mWindowHandle       { nativeWindowHandle },
              .mNativeWindowHandle { hwnd },
              .mX                  { windowInfo->x },
              .mY                  { windowInfo->y },
              .mW                  { windowInfo->cx },
              .mH                  { windowInfo->cy },
          } );
      } break;

      // Indicates a request to terminate an application
      case WM_QUIT:
      {
        // mRequestDeletion = true;
      } break;

      // - the window has already been resized ( if you want to resize the window, 
      //   use bgfx WM_USER_WINDOW_SET_SIZE );
      // - notify the logic thread that the windowstate has been updated
      case WM_SIZE:
      {
        DesktopEventApi::QueueEvent(
          DesktopEventApi::WindowResizeEvent
          {
            .mWindowHandle { nativeWindowHandle },
            .mWidth        { ( int )LOWORD( lParam ) },
            .mHeight       { ( int )HIWORD( lParam ) },
          } );
      } break;
      case WM_MOVE:
      {
        DesktopEventApi::QueueEvent(
          DesktopEventApi::WindowMoveEvent
          {
            .mWindowHandle { nativeWindowHandle },
            .mX            { ( int )( short )LOWORD( lParam ) },
            .mY            { ( int )( short )HIWORD( lParam ) },
          } );
      } break;

      case WM_CHAR:
      {
        static wchar_t sHighSurrogate{};
        wchar_t unit{ ( wchar_t )wParam };
        if( IS_HIGH_SURROGATE( unit ) )
        {
          sHighSurrogate = unit;
        }
        else if( IS_LOW_SURROGATE( unit ) )
        {
          wchar_t lowSurrogate{ unit };
          if( IS_SURROGATE_PAIR( sHighSurrogate, lowSurrogate ) )
          {
            Codepoint codepoint{ 0x10000
              + ( ( ( Codepoint )sHighSurrogate - HIGH_SURROGATE_START ) << 10 )
              + ( ( ( Codepoint )lowSurrogate - LOW_SURROGATE_START ) << 0 ) };
            sHighSurrogate = {};
            DesktopEventApi::QueueEvent( DesktopEventApi::KeyInputEvent{ codepoint } );
          }
        }
        else
        {
            sHighSurrogate = {}; // clear malformed input
            DesktopEventApi::QueueEvent( DesktopEventApi::KeyInputEvent{ ( Codepoint )unit } );
        }
      } break;
      case WM_SYSKEYDOWN: // fallthrough
      case WM_SYSKEYUP: // fallthrough
      case WM_KEYDOWN: // fallthrough
      case WM_KEYUP: // fallthrough
      {
        const bool wasDown{ ( lParam & ( ( LPARAM )1 << 30 ) ) != 0 };
        const bool isDown{ ( lParam & ( ( LPARAM )1 << 31 ) ) == 0 };
        if( isDown == wasDown )
          break;

        const Key key{ GetKey( ( u8 )wParam ) };
        if( key == Key::Count )
          break;
        DesktopEventApi::QueueEvent(
          DesktopEventApi::KeyStateEvent
          {
            .mKey { key },
            .mDown { isDown },
          } );
      } break;

      case WM_SETCURSOR:
      {
        if( LOWORD( lParam ) == HTCLIENT )
        {
          ::SetCursor( sCursor );
          return TRUE;
        }
      } break;

      case WM_SETFOCUS:
      {
        if( verboseFocus )
          LogApi::LogMessagePrintLine( "window gained keyboard focus " );
      } break;

      case WM_KILLFOCUS:
      {
        if( verboseFocus )
          LogApi::LogMessagePrintLine( "window about to lose keyboard focus" );
      } break;

      // Sent when a window belonging to a different application than the active window
      // is about to be activated.
      //
      // The message is sent to the application whose window is being activated
      // and to the application whose window is being deactivated.
      case WM_ACTIVATEAPP:
      {
        const DesktopEventApi::WindowActivationEvent::State state{ wParam == TRUE
          ? DesktopEventApi::WindowActivationEvent::Activated
          : DesktopEventApi::WindowActivationEvent::Deactivated };
        DesktopEventApi::QueueEvent(
          DesktopEventApi::WindowActivationEvent
          {
            .mWindowHandle { nativeWindowHandle },
            .mState        { state },
          } );
        if( verboseActivate && wParam )
          LogApi::LogMessagePrintLine( "Window activate!" );

        if( verboseActivate && !wParam )
          LogApi::LogMessagePrintLine( "Window deactivate!" );
      } break;

      case WM_CAPTURECHANGED:
      {
        if( verboseCapture )
          LogApi::LogMessagePrintLine( "WM_CAPTURECHANGED ( mouse capture lost )" );
      } break;


      // this is XBUTTON1 or XBUTTON2 ( side mouse buttons )
      case WM_XBUTTONDOWN:
      {
        SetActiveWindow( hwnd );
      } break;

      case WM_MBUTTONDOWN:
      case WM_LBUTTONDOWN:
      case WM_RBUTTONDOWN:
      {
        Key key{ Key::Count };
        if( uMsg == WM_LBUTTONDOWN ) { key = Key::MouseLeft; }
        if( uMsg == WM_RBUTTONDOWN ) { key = Key::MouseRight; }
        if( uMsg == WM_MBUTTONDOWN ) { key = Key::MouseMiddle; }
        DesktopEventApi::QueueEvent(
          DesktopEventApi::KeyStateEvent
          {
            .mKey  { key },
            .mDown { true },
          } );

        // make it so clicking the window brings the window to the top of the z order
        ::SetActiveWindow( hwnd );

        // Capture mouse input even when the mouse goes out of the client window rect
        if( !::GetCapture() )
          ::SetCapture( hwnd );

      } break;

      case WM_LBUTTONUP:
      case WM_MBUTTONUP:
      case WM_RBUTTONUP:
      {
        Key key{ Key::Count };
        if( uMsg == WM_LBUTTONUP ) { key = Key::MouseLeft; }
        if( uMsg == WM_RBUTTONUP ) { key = Key::MouseRight; }
        if( uMsg == WM_MBUTTONUP ) { key = Key::MouseMiddle; }
        DesktopEventApi::QueueEvent( DesktopEventApi::KeyStateEvent { .mKey  { key }, .mDown {}, } );

        // Release mouse input capturing
        if( hwnd == ::GetCapture() )
          ::SetCapture( nullptr );

      } break;

      case WM_MOUSEMOVE:
      {
        const int xPos{ GET_X_LPARAM( lParam ) };
        const int yPos{ GET_Y_LPARAM( lParam ) };
        DesktopEventApi::QueueEvent(
          DesktopEventApi::MouseMoveEvent
          {
            .mWindowHandle { nativeWindowHandle },
            .mX            { xPos },
            .mY            { yPos },
          } );
      } break;

      case WM_MOUSEWHEEL:
      {
        const short delta{ GET_WHEEL_DELTA_WPARAM( wParam ) };
        const float deltaScaled{ ( float )delta / WHEEL_DELTA };
        DesktopEventApi::QueueEvent( DesktopEventApi::MouseWheelEvent{ .mDelta{ deltaScaled } } );
      } break;

      case WM_DPICHANGED:
      {
        auto suggested_rect{ ( RECT* )lParam };
        const int x{ suggested_rect->left };
        const int y{ suggested_rect->top };
        const int w{ suggested_rect->right - suggested_rect->left };
        const int h{ suggested_rect->bottom - suggested_rect->top };
        ::SetWindowPos( hwnd, nullptr, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE );
        DesktopEventApi::QueueEvent( DesktopEventApi::WindowDpiChangedEvent{ .mWindowHandle{nativeWindowHandle } } );
        return 0;
      }
    }

    return ::DefWindowProcW( hwnd, uMsg, wParam, lParam );
  }

  static void RegisterWindowClass( Errors& errors )
  {
    // If you set the cursor here, calls to SetCursor cause it to flicker to the new cursor
    // before reverting back to the old cursor.

    const UINT fuLoad{
      LR_LOADFROMFILE // load a file ( not a resource )
    | LR_DEFAULTSIZE // default metrics based on the type (IMAGE_ICON, 32x32)
    | LR_SHARED };

    const char* iconPath{ "assets/grave.ico" };
    const auto icon{ ( HICON )LoadImage( nullptr, iconPath, IMAGE_ICON, 0, 0, fuLoad ) };;
    TAC_RAISE_ERROR_IF( !icon,
                        ShortFixedString::Concat( "Failed to load icon from: \"", iconPath, "\"" ) );



    // if the hcursor is null, then the window will display a spinning circle when you mouse over
    // your window until you call ::SetCursor
    //
    // However, if hCursor is set so something, such as ::LoadCursor( NULL, IDC_ARROW ), then
    // windows will override calls to ::SetCursor 1 second after you call them
    //
    // microsoft documentation:
    //   A handle to the class cursor.
    //   This member must be a handle to a cursor resource.
    //   If this member is NULL, an application must explicitly set the cursor shape whenever
    //   the mouse moves into the application's window.
    const HCURSOR hCursor{};

    const WNDCLASSEXW wc
    {
      .cbSize        { sizeof( WNDCLASSEXW ) },
      .style         { CS_HREDRAW | CS_VREDRAW }, // redraw window on movement or size adjustment
      .lpfnWndProc   { WindowProc },
      .hInstance     { Win32GetStartupInstance() },
      .hIcon         { icon },
      .hCursor       { hCursor },
      .hbrBackground { ( HBRUSH )GetStockObject( BLACK_BRUSH ) },
      .lpszClassName { sClassName },
      .hIconSm       {}, // If null, the system searches for a small icon from the hIcon member
    };

    TAC_RAISE_ERROR_IF( !RegisterClassExW( &wc ), "Failed to register window class" );
  }

  // -----------------------------------------------------------------------------------------------

  void Platform::PlatformImGui( Errors& errors )
  {
    TAC_UNUSED_PARAMETER( errors );
    if( !ImGuiCollapsingHeader( "Platform::PlatformImGui" ) )
      return;

    TAC_IMGUI_INDENT_BLOCK;

    int hwndCount{};


    for( WindowHandle windowHandle : AppWindowApiBackend::WindowIterator() )
    {
      if( AppWindowApiBackend::WindowState * windowState{
        AppWindowApiBackend::FindWindowStateFromWH( windowHandle ) } )
      {
        if( const NativeWindowHandle nwh{ windowState->mNativeWindowHandle };
            nwh.mPointer )
        {
          const ShortFixedString text{
            ShortFixedString::Concat(
              "Window ",
              ToString( windowHandle.GetIdx() ),
              " has HWND ",
              ToString( ( void* )nwh.mPointer ) ) };

          ImGuiText( text );
          hwndCount++;
        }
      }
    }

    if( !hwndCount )
      ImGuiText( "No windows... how are you seeing this?" );
  }

  static auto FindMouseHoveredWindow() -> WindowHandle
  {
    if( POINT cursorPos; ::GetCursorPos( &cursorPos ) )
      if( const HWND cursorHwnd{ ::WindowFromPoint( cursorPos ) } )
        for( const WindowHandle currWindowHandle : AppWindowApiBackend::WindowIterator() )
          if( const AppWindowApiBackend::WindowState * windowState{
            AppWindowApiBackend::FindWindowStateFromWH( currWindowHandle ) } )
            if( NativeWindowHandleToHWND( windowState->mNativeWindowHandle ) == cursorHwnd )
              return currWindowHandle;
    return {};
  }

  void Platform::PlatformFrameBegin( Errors& ) 
  {
    MSG msg{};
    while( PeekMessageW( &msg, nullptr, 0, 0, PM_REMOVE ) )
    {
      TranslateMessage( &msg );
      DispatchMessageW( &msg );
    }

    sMouseHoveredWindow = FindMouseHoveredWindow();
  }

  void Platform::PlatformFrameEnd( Errors& errors ) 
  {
    TAC_UNUSED_PARAMETER( errors );
    //Win32MouseEdgeUpdate();
    //const WindowHandle windowHandle{Win32MouseEdgeGetCursorHovered()};
    const WindowHandle windowHandle{ sMouseHoveredWindow };
    DesktopEventApi::QueueEvent( DesktopEventApi::CursorUnobscuredEvent{ .mWindowHandle{ windowHandle } } );
  }

  auto Platform::PlatformSpawnWindow( const PlatformSpawnWindowParams& params, Errors& errors ) -> NativeWindowHandle
  {
    const WindowHandle& windowHandle{ params.mHandle };

    int x{ params.mPos.x };
    int y{ params.mPos.y };
    int w{ params.mSize.x };
    int h{ params.mSize.y };

    const DWORD windowStyle{ WS_POPUP };
    if( w && h )
    {
      RECT requestedRect{ 0, 0, w, h };
      if( !AdjustWindowRect( &requestedRect, windowStyle, FALSE ) )
        TAC_ASSERT_INVALID_CODE_PATH;
      w = requestedRect.right - requestedRect.left;
      h = requestedRect.bottom - requestedRect.top;
    }
    else
    {
      const v2i monitorSize{ OS::OSGetPrimaryMonitor().mSize };
      const int monitorW{ monitorSize.x };
      const int monitorH{ monitorSize.y };
      x = monitorW / 4;
      y = monitorH / 4;
      w = monitorW / 2;
      h = monitorH / 2;
    }


    // TODO: handle spawning a window not contained within any monitor

    TAC_ASSERT( w && h );
    sWindowUnderConstruction = windowHandle;
    const HINSTANCE hinst{ Win32GetStartupInstance() };

    // Name of the window, displayed in the window's title bar or alt-tab menu,
    // converted from utf8 to utf16
    Array<wchar_t, 256> nameW{};
    const int nameWLen{ MultiByteToWideChar(
      CP_UTF8,
      0,
      params.mName.data(),
      params.mName.size(),
      nameW.data(),
      nameW.size() - 1 ) };
    nameW[ nameWLen ] = L'\0';

    const HWND hwnd{ CreateWindowExW( 0,
                                      sClassName,
                                      nameW.data(),
                                      windowStyle,
                                      x, y, w, h,
                                      sParentHWND,
                                      nullptr,
                                      hinst,
                                      nullptr ) };
    if( !hwnd )
    {
      const String lastErrorString{ Win32GetLastErrorString() };
      String msg;
      msg += "\nhttps://docs.microsoft.com/en-us/windows/desktop/api/winuser/nf-winuser-createwindowexa";
      msg += "\n - This function typically fails for one of the following reasons";
      msg += "\n - an invalid parameter value";
      msg += "\n - the system class was registered by a different module";
      msg += "\n - The WH_CBT hook is installed and returns a failure code";
      msg += "\n - if one of the controls in the dialog template is not registered, or its window window procedure fails WM_CREATE or WM_NCCREATE";
      msg += "\nGetLastError() returned: ";
      msg += lastErrorString;
      TAC_RAISE_ERROR_RETURN( msg );
    }

    SetFocus( hwnd ); // Sets the keyboard focus to the specified window
    SetWindowLong( hwnd, GWL_STYLE, 0 );

    // Brings the thread that created the specified window into the foreground and activates the window.
    // Keyboard input is directed to the window, and various visual cues are changed for the user.
    // The system assigns a slightly higher priority to the thread that created the foreground window
    // than it does to other threads.
    SetForegroundWindow( hwnd );

    ShowWindow( hwnd, Win32GetStartupCmdShow() );
#if 0
    sParentHWND = sParentHWND ? sParentHWND : hwnd; // combine windows into one tab group
#endif
    return NativeWindowHandle{ .mPointer{ hwnd } };
  }

  void Platform::PlatformDespawnWindow( NativeWindowHandle handle ) 
  {
    const HWND hwnd{ NativeWindowHandleToHWND( handle ) };
    ::DestroyWindow( hwnd );
  }

  void Platform::PlatformMinimizeWindow( NativeWindowHandle h )
  {
    const HWND hwnd{ NativeWindowHandleToHWND( h ) };
    ::ShowWindow( hwnd, SW_MINIMIZE );
  }

  void Platform::PlatformSetWindowPos( NativeWindowHandle nwh, v2i pos) 
  {

    const HWND hwnd{ NativeWindowHandleToHWND( nwh ) };

    RECT rect;
    if( !::GetWindowRect( hwnd, &rect ) )
    {
      //String errStr{ Win32GetLastErrorString() };
      return;
    }

    const int x{ pos.x };
    const int y{ pos.y };
    const int w{ rect.right - rect.left };
    const int h{ rect.bottom - rect.top };
    ::SetWindowPos( hwnd, nullptr, x, y, w, h, SWP_ASYNCWINDOWPOS );
  }

  void Platform::PlatformSetMouseCursor( PlatformMouseCursor cursor ) 
  {
    static HCURSOR cursorArrow { LoadCursor( nullptr, IDC_ARROW ) };
    static HCURSOR cursorArrowNS { LoadCursor( nullptr, IDC_SIZENS ) };
    static HCURSOR cursorArrowEW { LoadCursor( nullptr, IDC_SIZEWE ) };
    static HCURSOR cursorArrowNE_SW { LoadCursor( nullptr, IDC_SIZENESW ) };
    static HCURSOR cursorArrowNW_SE { LoadCursor( nullptr, IDC_SIZENWSE ) };
    static HCURSOR cursorArrowNSEW { LoadCursor( nullptr, IDC_SIZEALL ) };
    switch( cursor )
    {
    case PlatformMouseCursor::kNone:        ::SetCursor( sCursor = nullptr );          break;
    case PlatformMouseCursor::kArrow:       ::SetCursor( sCursor = cursorArrow );      break;
    case PlatformMouseCursor::kResizeNS:    ::SetCursor( sCursor = cursorArrowNS );    break;
    case PlatformMouseCursor::kResizeEW:    ::SetCursor( sCursor = cursorArrowEW );    break;
    case PlatformMouseCursor::kResizeNE_SW: ::SetCursor( sCursor = cursorArrowNE_SW ); break;
    case PlatformMouseCursor::kResizeNW_SE: ::SetCursor( sCursor = cursorArrowNW_SE ); break;
    case PlatformMouseCursor::kResizeNSEW:  ::SetCursor( sCursor = cursorArrowNSEW );  break;
    default: TAC_ASSERT_INVALID_CASE( cursor );                                        break;
    }
  }

  void Platform::PlatformSetWindowSize( NativeWindowHandle nwh, v2i size) 
  {
    const HWND hwnd{ NativeWindowHandleToHWND( nwh ) };

    RECT rect;
    if( !::GetWindowRect( hwnd, &rect ) )
    {
      //String errStr{ Win32GetLastErrorString() };
      return;
    }

    const int x{ rect.left };
    const int y{ rect.top };
    const int w{ size.x };
    const int h{ size.y };
    ::SetWindowPos( hwnd, nullptr, x, y, w, h, SWP_ASYNCWINDOWPOS );
  }

  auto Platform::PlatformGetMouseHoveredWindow() -> WindowHandle
  {
    return sMouseHoveredWindow;
  }

  // -----------------------------------------------------------------------------------------------


} // namespace Tac

void Tac::Win32WindowManagerInit( Errors& errors )
{
  RegisterWindowClass( errors );
}
