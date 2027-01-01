#include "tac_desktop_event.h" // self-inc

#include "tac-desktop-app/desktop_event/tac_desktop_event.h"
#include "tac-engine-core/graphics/ui/imgui/tac_imgui.h"
#include "tac-engine-core/hid/tac_app_keyboard_api.h"
#include "tac-engine-core/hid/tac_keyboard_backend.h"
#include "tac-engine-core/window/tac_window_backend.h"
#include "tac-std-lib/containers/tac_ring_vector.h"
#include "tac-std-lib/error/tac_error_handling.h"

#include <variant>

namespace Tac
{
  using DesktopEvent = std::variant<
    DesktopEventApi::CursorUnobscuredEvent,
    DesktopEventApi::KeyInputEvent,
    DesktopEventApi::KeyStateEvent,
    DesktopEventApi::MouseMoveEvent,
    DesktopEventApi::MouseWheelEvent,
    DesktopEventApi::WindowActivationEvent,
    DesktopEventApi::WindowCreateEvent,
    DesktopEventApi::WindowDestroyEvent,
    DesktopEventApi::WindowMoveEvent,
    DesktopEventApi::WindowResizeEvent,
    DesktopEventApi::WindowVisibleEvent,
    DesktopEventApi::WindowDpiChangedEvent >;

  // Grows as needed, because Tac::WindowProc still spews out events while a popupbox is open
  static RingVector< DesktopEvent > sEventQueue;

  // -----------------------------------------------------------------------------------------------

  void DesktopEventApi::QueueEvent( const WindowActivationEvent& data ) { sEventQueue.Push( data ); }
  void DesktopEventApi::QueueEvent( const WindowCreateEvent& data )     { sEventQueue.Push( data ); }
  void DesktopEventApi::QueueEvent( const WindowDestroyEvent& data )    { sEventQueue.Push( data ); }
  void DesktopEventApi::QueueEvent( const CursorUnobscuredEvent& data ) { sEventQueue.Push( data ); }
  void DesktopEventApi::QueueEvent( const KeyInputEvent& data )         { sEventQueue.Push( data ); }
  void DesktopEventApi::QueueEvent( const KeyStateEvent& data )         { sEventQueue.Push( data ); }
  void DesktopEventApi::QueueEvent( const MouseMoveEvent& data )        { sEventQueue.Push( data ); }
  void DesktopEventApi::QueueEvent( const MouseWheelEvent& data )       { sEventQueue.Push( data ); }
  void DesktopEventApi::QueueEvent( const WindowMoveEvent& data )       { sEventQueue.Push( data ); }
  void DesktopEventApi::QueueEvent( const WindowResizeEvent& data )     { sEventQueue.Push( data ); }
  void DesktopEventApi::QueueEvent( const WindowVisibleEvent& data )    { sEventQueue.Push( data ); }
  void DesktopEventApi::QueueEvent( const WindowDpiChangedEvent& data ) { sEventQueue.Push( data ); }

  void DesktopEventApi::ApplyQueuedEvents( Errors& errors )
  {
    while( !sEventQueue.empty() )
    {
      const DesktopEvent desktopEvent{ sEventQueue.Pop() };
      TAC_CALL( std::visit( [ & ]( const auto& data ) { HandleEvent( data, errors ); }, desktopEvent ) );
    }
  }

  void DesktopEventApi::HandleEvent( const DesktopEventApi::WindowVisibleEvent& data, Errors& ) 
  {
    if( AppWindowApiBackend::WindowState * windowState{
      AppWindowApiBackend::FindWindowStateFromNWH( data.mWindowHandle ) } )
      windowState->mShown = data.mVisible;
  }

  void DesktopEventApi::HandleEvent( const DesktopEventApi::WindowActivationEvent& data, Errors& )
  {
    // Release all keys on deactivation
    if( data.mState == DesktopEventApi::WindowActivationEvent::State::Deactivated )
    {
      for( int i{}; i < ( int )Key::Count; ++i )
      {
        const Key key{ ( Key )i };
        AppKeyboardApiBackend::sUIKeyboardBackend.SetKeyState( key, AppKeyboardApiBackend::KeyState::Up );
        AppKeyboardApiBackend::sGameKeyboardBackend.SetKeyState( key, AppKeyboardApiBackend::KeyState::Up );
      }
    }
  }

  void DesktopEventApi::HandleEvent( const DesktopEventApi::WindowDestroyEvent& data, Errors& ) 
  {
    AppWindowApiBackend::OnWindowDestroyed( data.mWindowHandle );
  }

  void DesktopEventApi::HandleEvent( const DesktopEventApi::WindowCreateEvent& data, Errors& errors ) 
  {
    const AppWindowApiBackend::WindowCreatedParams params
    {
      .mNWH  { data.mWindowHandle },
      .mPos  { data.mX, data.mY  },
      .mSize { data.mW, data.mH  },
    };
    AppWindowApiBackend::OnWindowCreated( params, errors );
  }

  void DesktopEventApi::HandleEvent( const DesktopEventApi::CursorUnobscuredEvent& data, Errors& ) 
  {
    AppWindowApiBackend::sAppHovered = data.mWindowHandle;
  }

  void DesktopEventApi::HandleEvent( const DesktopEventApi::KeyInputEvent& data, Errors& ) 
  {
    AppKeyboardApiBackend::sUIKeyboardBackend.SetCodepoint( data.mCodepoint );
    if( !UIKeyboardApi::sWantCaptureKeyboard )
      AppKeyboardApiBackend::sGameKeyboardBackend.SetCodepoint( data.mCodepoint );
  }

  void DesktopEventApi::HandleEvent( const DesktopEventApi::KeyStateEvent& data, Errors& ) 
  {
    const AppKeyboardApiBackend::KeyState state{ data.mDown
      ? AppKeyboardApiBackend::KeyState::Down
      : AppKeyboardApiBackend::KeyState::Up };

    AppKeyboardApiBackend::sUIKeyboardBackend.SetKeyState( data.mKey, state );
    if( !UIKeyboardApi::sWantCaptureKeyboard )
      AppKeyboardApiBackend::sGameKeyboardBackend.SetKeyState( data.mKey, state );
  }

  void DesktopEventApi::HandleEvent( const DesktopEventApi::MouseMoveEvent& data, Errors& )
  {
    if( const AppWindowApiBackend::WindowState * windowState{
      AppWindowApiBackend::FindWindowStateFromNWH( data.mWindowHandle ) } )
    {
      const v2 screenSpaceMousePos{ windowState->mPos + v2 { ( float )data.mX, ( float )data.mY } };
      AppKeyboardApiBackend::sUIKeyboardBackend.SetScreenspaceMousePos( screenSpaceMousePos );
      if( !UIKeyboardApi::sWantCaptureMouse )
        AppKeyboardApiBackend::sGameKeyboardBackend.SetScreenspaceMousePos( screenSpaceMousePos );
    }

  }

  void DesktopEventApi::HandleEvent( const DesktopEventApi::MouseWheelEvent& data, Errors& ) 
  {
    AppKeyboardApiBackend::sUIKeyboardBackend.AddMouseWheelDelta( data.mDelta );
    if( !UIKeyboardApi::sWantCaptureMouse )
      AppKeyboardApiBackend::sGameKeyboardBackend.AddMouseWheelDelta( data.mDelta );
  }

  void DesktopEventApi::HandleEvent( const DesktopEventApi::WindowMoveEvent& data, Errors& ) 
  {
    if( AppWindowApiBackend::WindowState * windowState{
      AppWindowApiBackend::FindWindowStateFromNWH( data.mWindowHandle ) } )
      windowState->mPos = v2i( data.mX, data.mY );
  }

  void DesktopEventApi::HandleEvent( const DesktopEventApi::WindowResizeEvent& data, Errors& errors ) 
  {
    AppWindowApiBackend::OnWindowSize( data.mWindowHandle, v2i( data.mWidth, data.mHeight ), errors );
  }

  void DesktopEventApi::HandleEvent( const DesktopEventApi::WindowDpiChangedEvent& data, Errors& )
  {
    WindowHandle wh{ AppWindowApiBackend::FindWindowHandleFromNWH( data.mWindowHandle ) };
    ImGuiPlatformHandleDpiChange( wh );
  }


} // namespace Tac
