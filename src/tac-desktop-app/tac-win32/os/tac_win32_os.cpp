
#include "tac-engine-core/shell/tac_shell.h"
#include "tac-engine-core/os/tac_os.h"
#include "tac-std-lib/containers/tac_set.h"
#include "tac-std-lib/dataprocess/tac_log.h"
#include "tac-std-lib/error/tac_error_handling.h"
#include "tac-std-lib/filesystem/tac_filesystem.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h"
#include "tac-win32/filedialog/tac_win32_file_dialog.h"
#include "tac-win32/tac_win32.h"

#include <filesystem>
#include <cstdio> // snprintf
#include <mutex>

#include <Shlobj.h> // SHGetKnownFolderPath

#include <shellapi.h> // ShellExecuteA

namespace Tac
{


  using MONITOR_DPI_TYPE = enum { MDT_EFFECTIVE_DPI = 0, MDT_ANGULAR_DPI = 1, MDT_RAW_DPI = 2, MDT_DEFAULT = MDT_EFFECTIVE_DPI };
  using PFN_GetDpiForMonitor = HRESULT( WINAPI* )( HMONITOR, MONITOR_DPI_TYPE, UINT*, UINT* );        // Shcore.lib + dll, Windows 8.1+

  static auto Win32GetMonitorDpi( HMONITOR monitor ) -> int
  {
    TAC_ASSERT( monitor );
    if( _IsWindows8Point1OrGreater() )
    {
      static HINSTANCE shcore_dll{ ::LoadLibraryA( "shcore.dll" ) }; // Reference counted per-process
      static PFN_GetDpiForMonitor GetDpiForMonitorFn;
      if( !GetDpiForMonitorFn && shcore_dll )
        GetDpiForMonitorFn = ( PFN_GetDpiForMonitor )::GetProcAddress( shcore_dll, "GetDpiForMonitor" );
      if( GetDpiForMonitorFn )
      {
        UINT xdpi{};
        UINT ydpi{};
        HRESULT hr{ GetDpiForMonitorFn( ( HMONITOR )monitor, MDT_EFFECTIVE_DPI, &xdpi, &ydpi ) };
        TAC_ASSERT( hr == S_OK );
        return (int)xdpi; // assumed same as y
      }
    }

    TAC_ASSERT_UNIMPLEMENTED; // Should this be demoted to a warning?
    return USER_DEFAULT_SCREEN_DPI;
  }

  static auto Win32MonitorToTacMonitor( HMONITOR win32Monitor ) -> Monitor
  {
    const int dpi{ Win32GetMonitorDpi( win32Monitor ) };

    MONITORINFO info  {};
    info.cbSize = sizeof(info);
    if( !TAC_VERIFY( ::GetMonitorInfo( win32Monitor, &info ) ) )
      return {};

    int w{ info.rcMonitor.right - info.rcMonitor.left };
    int h{ info.rcMonitor.bottom - info.rcMonitor.top };
    int x{ info.rcMonitor.left };
    int y{ info.rcMonitor.top };

    return Monitor
    {
      .mPos { x, y },
      .mSize { w, h},
      .mDpi  { dpi},
    };
  }

  static auto Win32OSGetPrimaryMonitor() -> Monitor
  {
    return Win32MonitorToTacMonitor( ::MonitorFromPoint( POINT{}, MONITOR_DEFAULTTOPRIMARY ) );
  }


  static auto Win32OSGetMonitorAtPoint( v2 p ) -> Monitor
  {
    POINT point{ ( LONG )p.x, ( LONG )p.y };
    HMONITOR win32Monitor{ ::MonitorFromPoint( point, MONITOR_DEFAULTTONEAREST ) };
    return Win32MonitorToTacMonitor( win32Monitor );
  }

  static auto Win32OSGetMonitorFromNativeWindowHandle ( NativeWindowHandle nwh ) -> Monitor
  {
    HWND hwnd{ NativeWindowHandleToHWND( nwh) };
    HMONITOR win32Monitor{ ::MonitorFromWindow( hwnd, MONITOR_DEFAULTTOPRIMARY ) };
    return Win32MonitorToTacMonitor( win32Monitor );
  }

  static void Win32OSSetScreenspaceCursorPos( const v2& pos, Errors& errors )
  {
    TAC_RAISE_ERROR_IF( !SetCursorPos( ( int )pos.x, ( int )pos.y ), Win32GetLastErrorString() );
  }

  static auto Win32OSGetLoadedDLL( StringView name ) -> void*
  {
    return GetModuleHandleA( String( name ).c_str() ) ;
  }

  static auto Win32OSLoadDLL( StringView path ) -> void*
  {
    return LoadLibraryA( String( path ).c_str() );
  }

  static auto Win32OSGetProcAddr( void* dll, StringView path ) -> void*
  {
    return GetProcAddress( ( HMODULE )dll, String( path ).c_str() );
  }

  static void Win32OSOpenPath( const UTF8Path& path, Errors& errors )
  {
    String pathStr{ path };
    pathStr.replace( "/", "\\" ); // <-- important
    const INT_PTR shellExecuteResult{ ( INT_PTR )
      ::ShellExecuteA( nullptr, "open", pathStr.data(), nullptr, nullptr, SW_SHOWDEFAULT ) };
    TAC_RAISE_ERROR_IF( shellExecuteResult <= 32, Win32GetLastErrorString() );
  }

  static bool Win32OSTryAlertUser( StringView s )
  {
    // If unattended, nobody is there to click ok
    if( OS::CmdLineIsFlagPresent( "unattended" ) )
      return false;

    MessageBox( nullptr, s.data(), nullptr, MB_OK | MB_TASKMODAL | MB_SETFOREGROUND );
    return true;
  }

  static auto GetRoamingAppDataUTF8Path( Errors& errors ) -> UTF8Path
  {
    PWSTR outPath {};
    const HRESULT hr {
      SHGetKnownFolderPath( FOLDERID_RoamingAppData, KF_FLAG_CREATE, nullptr, &outPath ) };
    TAC_ON_DESTRUCT( CoTaskMemFree( outPath ) );
    TAC_RAISE_ERROR_IF_RETURN( hr != S_OK, "Failed to get roaming folder" );
    return (char*)std::filesystem::path( outPath ).u8string().c_str();
  }

  static auto Win32OSGetApplicationDataPath( Errors& errors ) -> UTF8Path
  {
    TAC_DECL_RET( UTF8Path path{ GetRoamingAppDataUTF8Path( errors ) } );
    TAC_ASSERT( path.Exists() );

    path /= Shell::sShellStudioName;
    path.CreateDir();
    TAC_ASSERT( path.Exists() );

    path /= Shell::sShellAppName;
    path.CreateDir();
    TAC_ASSERT( path.Exists() );

    return path;
  }

  static void Win32DebuggerLogSink( const StringView sv, LogApi::Severity )
  {
    OutputDebugStringA( String( sv ).c_str() );
  }

  static void Win32AssertCallback( AssertFns::CallbackParams params )
  {
    if( !params.mIsFatal )
    {
      static std::mutex sMutex;
      static Set< String > sAlerted;
      const std::lock_guard lock( sMutex );
      if( !kIsDebugMode || sAlerted.contains( params.mMsg ) )
        return;

      sAlerted.insert( params.mMsg );
    }

    Win32OSTryAlertUser( params.mMsg );
    Win32DebugBreak();
  }

  // -----------------------------------------------------------------------------------------------

  static LPTOP_LEVEL_EXCEPTION_FILTER sPrevExceptionFilter;

  // This function writes an unhandled exception to the log
  static auto WINAPI Win32UnhandledExceptionFilter( EXCEPTION_POINTERS* info ) -> LONG
  {
    const LONG result{ sPrevExceptionFilter ? sPrevExceptionFilter( info ) : EXCEPTION_CONTINUE_SEARCH };

    { static bool sEntered; if( sEntered ) return result; sEntered = true; } // Prevent recursion

    const EXCEPTION_RECORD* record{ info->ExceptionRecord };
    const DWORD code{ record->ExceptionCode };
    void* addr{ record->ExceptionAddress };

    const char* codeStr{ [ code ]() -> const char*
    {
      switch( code )
      {
#define CASE( c ) case c: return #c;
        CASE( EXCEPTION_ACCESS_VIOLATION );
        CASE( EXCEPTION_ARRAY_BOUNDS_EXCEEDED );
        CASE( EXCEPTION_BREAKPOINT );
        CASE( EXCEPTION_DATATYPE_MISALIGNMENT );
        CASE( EXCEPTION_FLT_DIVIDE_BY_ZERO );
        CASE( EXCEPTION_FLT_INVALID_OPERATION );
        CASE( EXCEPTION_ILLEGAL_INSTRUCTION );
        CASE( EXCEPTION_IN_PAGE_ERROR );
        CASE( EXCEPTION_INT_DIVIDE_BY_ZERO );
        CASE( EXCEPTION_INT_OVERFLOW );
        CASE( EXCEPTION_NONCONTINUABLE_EXCEPTION );
        CASE( EXCEPTION_PRIV_INSTRUCTION );
        CASE( EXCEPTION_STACK_OVERFLOW );
#undef CASE
      default: return "unknown exception";
      }
    }() };

    // Report module + offset rather than the raw address. With ASLR the raw address changes every
    // run, but the offset can be looked up in the pdb
    char moduleName[ MAX_PATH ]{ "?" };
    HMODULE module{};
    const DWORD moduleFlags{
      GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT };
    if( GetModuleHandleExA( moduleFlags, ( LPCSTR )addr, &module ) )
      GetModuleFileNameA( module, moduleName, MAX_PATH );

    const unsigned long long offset{ ( unsigned long long )( ( UINT_PTR )addr - ( UINT_PTR )module ) };

    char msg[ 1024 ];
    int n{ std::snprintf( msg,
                          sizeof( msg ),
                          "Unhandled exception 0x%08lX %s at %s+0x%llX",
                          code,
                          codeStr,
                          moduleName,
                          offset ) };
    n = n < 0 ? 0 : n >= ( int )sizeof( msg ) ? ( int )sizeof( msg ) - 1 : n;

    // https://learn.microsoft.com/en-us/windows/win32/api/winnt/ns-winnt-exception_record
    if( ( code == EXCEPTION_ACCESS_VIOLATION || code == EXCEPTION_IN_PAGE_ERROR )
        && record->NumberParameters >= 2 )
    {
      const ULONG_PTR op{ record->ExceptionInformation[ 0 ] };
      const char* opStr{
        op == 0 ? "reading" : op == 1 ? "writing" : op == 8 ? "executing" : "accessing" };
      std::snprintf( msg + n,
                     sizeof( msg ) - n,
                     " %s 0x%llX",
                     opStr,
                     ( unsigned long long )record->ExceptionInformation[ 1 ] );
    }

    LogApi::LogFatal( msg );

    return result;
  }

} // namespace Tac

void Tac::Win32OSInit()
{
  LogApi::LogAddSink( Win32DebuggerLogSink );
  AssertFns::AddAssertCallback( Win32AssertCallback );

  ULONG stackGuarantee{ 64 * 1024 }; // Reserve stack for exception filter in case of stack overflow
  SetThreadStackGuarantee( &stackGuarantee );
  sPrevExceptionFilter = SetUnhandledExceptionFilter( Win32UnhandledExceptionFilter );

  OS::OSDebugBreak = Win32DebugBreak;
  OS::OSTryAlertUser = Win32OSTryAlertUser;
  OS::OSGetApplicationDataPath = Win32OSGetApplicationDataPath;
  OS::OSSaveDialog = Win32FileDialogSave;
  OS::OSOpenDialog = Win32FileDialogOpen;
  OS::OSGetPrimaryMonitor = Win32OSGetPrimaryMonitor;
  OS::OSGetMonitorAtPoint = Win32OSGetMonitorAtPoint;
  OS::OSGetMonitorFromNativeWindowHandle = Win32OSGetMonitorFromNativeWindowHandle;
  OS::OSSetScreenspaceCursorPos = Win32OSSetScreenspaceCursorPos;
  OS::OSGetLoadedDLL = Win32OSGetLoadedDLL;
  OS::OSLoadDLL = Win32OSLoadDLL;
  OS::OSGetProcAddress = Win32OSGetProcAddr;
  OS::OSOpenPath = Win32OSOpenPath;
}

