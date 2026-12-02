// This file is the only place where Tac includes windows.h
// It contains the windows defines ( ie: WIN32_LEAN_AND_MEAN ),
// some windows helper functions, and implementations of
// functions that atm don't yet exist in the std library,
// to be hooked into the shell
//
// ^ jk, opengl stuff includes windows.h too, and it does so
// inside an extern c block. Replacing their include with
// this file causes wacky errors

#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>
#include <Windowsx.h>
#undef CreateWindow

#include "tac-engine-core/window/tac_window_handle.h"

namespace Tac { struct Errors; struct String; }

namespace Tac
{
  void Win32SetStartupParams( HINSTANCE, HINSTANCE, LPSTR, int );
  auto Win32GetStartupInstance() -> HINSTANCE;
  auto Win32GetStartupPrevInstance() -> HINSTANCE;
  auto Win32GetStartupCmdLine() -> LPSTR;
  auto Win32GetStartupCmdShow() -> int;
  auto Win32ErrorStringFromDWORD( DWORD ) -> String;

  //   This function is deleted because any api functions that returns an HRESULT
  //   also specify the possible HRESULT values/reasons.
  auto Win32ErrorStringFromHRESULT( HRESULT ) -> String = delete;

  auto Win32GetLastErrorString() -> String;
  void Win32DebugBreak();
  void Win32OSInit();

  void HrCallAux( const HRESULT, const char*, Errors& );

  HWND NativeWindowHandleToHWND( NativeWindowHandle );

  BOOL _IsWindowsVersionOrGreater( WORD, WORD, WORD );
}

#define _IsWindows8Point1OrGreater() _IsWindowsVersionOrGreater(HIBYTE(0x0603), LOBYTE(0x0603), 0) // _WIN32_WINNT_WINBLUE
#define _IsWindows10OrGreater()      _IsWindowsVersionOrGreater(HIBYTE(0x0A00), LOBYTE(0x0A00), 0) // _WIN32_WINNT_WINTHRESHOLD / _WIN32_WINNT_WIN10

#define TAC_HR_CALL( fn ) do{                                                                      \
  const HRESULT hr { fn };                                                                         \
  const bool failed { FAILED( hr ) };                                                              \
  if( failed )                                                                                     \
  {                                                                                                \
    TAC_CALL( Tac::HrCallAux( hr, #fn, errors ) );                                                 \
  }                                                                                                \
} while( false )

#define TAC_HR_CALL_RET( fn ) do{                                                                  \
  const HRESULT hr { fn };                                                                         \
  const bool failed { FAILED( hr ) };                                                              \
  if( failed )                                                                                     \
  {                                                                                                \
    TAC_CALL_RET( Tac::HrCallAux( hr, #fn, errors ) );                                             \
  }                                                                                                \
} while( false )

