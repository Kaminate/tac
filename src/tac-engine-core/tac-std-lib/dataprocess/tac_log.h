// Given a block of memory, treat it as a ring buffer to keep a log
//
// TODO: this whole file is retarded, just use a fuckin Vector<char>
//
// I'm sure the ring buffer can be useful, just not as a log

#pragma once

#include "tac-std-lib/error/tac_stack_frame.h"
#include "tac-std-lib/string/tac_string_view.h"
#include "tac-std-lib/filesystem/tac_filesystem.h"

namespace Tac
{

#if 0
  using LogNumber = u32;

  struct LogWindow
  {
    LogWindow();
    ~LogWindow();
    void ClearData();
    void Clear();
    void Resize( int );
    void Push( StringView );
    void Pop();
    void Read( char* dst, int beginIndex, int bytes );
    auto ReadStringLength( int beginIndex ) -> LogNumber;
    void Write( void*, int );
    void DebugImgui();
    auto VisualizeLog() -> String;

    char*     mBytes          {};
    int       mBeginIndex     {};
    int       mByteCount      {};
    int       mBytesUsed      {};
    bool      mIsVisible      {};
    int       mStringCount    {};
    String    mText           { "" };
    int       mNewSize        { 100 };
    bool      mScrollToBottom {};
  };
#endif

  // -----------------------------------------------------------------------------------------------

  struct LogScope
  {
    ~LogScope();
  };

  // The purpose of this log here is so that if this program is run outside of a debugger,
  // (for example from PIX), and something goes wrong, there is diagnostics information.
  namespace LogApi
  {
    enum Severity
    {
      kDebug,   // Sinks only
      kInfo,    // Buffered, flushed on a timer
      kWarning, // Flushes
      kError,   // Flushes
    };
    using Sink = void( * )( StringView, Severity );

    void LogAddSink( Sink );
    void LogMessagePrint( StringView, Severity = kInfo );
    void LogMessagePrintLine( StringView, Severity = kInfo );
    void LogFlush();
    void LogUpdate();
    void LogFatal( StringView );
    void LogSetPath( const UTF8Path& );
  }

} // namespace Tac

#define TAC_MEDIEVAL_DEBUG Tac::LogApi::LogMessagePrintLine( TAC_STACK_FRAME.Stringify(), Tac::LogApi::Severity::kError )

