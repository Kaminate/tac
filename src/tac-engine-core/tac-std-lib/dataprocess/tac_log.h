#pragma once

#include "tac-std-lib/error/tac_stack_frame.h"
#include "tac-std-lib/string/tac_string_view.h"
#include "tac-std-lib/filesystem/tac_filesystem.h"

namespace Tac
{

  // -----------------------------------------------------------------------------------------------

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

