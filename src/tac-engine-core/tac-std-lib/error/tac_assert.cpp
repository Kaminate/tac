#include "tac_assert.h" // self-inc

#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/dataprocess/tac_log.h"
#include "tac-std-lib/containers/tac_vector.h"

#include <cstdlib> // std::_Exit

namespace Tac
{
  static Vector< AssertFns::Callback > sCallbacks {};

  static auto Format( StringView kind, StringView message, StackFrame sf ) -> String
  {
    return String() + kind + " FAILED( " + message + " ) " + "in " + sf.Stringify();
  }

  void AssertFns::AddAssertCallback( Callback cb ) { sCallbacks.push_back( cb ); }

  void AssertFns::HandleAssert( StringView message, StackFrame sf )
  {
    const String str{ Format( "ASSERT", message, sf ) };
    LogApi::LogFatal( str );

    for( Callback cb : sCallbacks )
      cb( CallbackParams{ .mMsg { str }, .mIsFatal { true } } );

    std::_Exit( -1 ); // Doesn't run static dtors or show dialogs like std::exit/std::abort
  }

  void AssertFns::HandleVerifyFailed( StringView message, StackFrame sf )
  {
    // Not fatal, so it goes through the log normally
    const String str{ Format( "VERIFY", message, sf ) };
    LogApi::LogMessagePrintLine( str, LogApi::kError );

    for( Callback cb : sCallbacks )
      cb( CallbackParams{ .mMsg { str }, .mIsFatal { false } } );
  }

  void AssertFns::HandleAssertCase( const char* name, int val, StackFrame sf )
  {
    const String str { String() + "Invalid switch case: " + name + " = " + Tac::ToString( val ) };
    HandleAssert( str, sf );
  }

  void AssertFns::HandleAssertIndex( unsigned i, unsigned n, StackFrame sf )
  {
    const String str{ String()
      + "Index "
      + Tac::ToString( i )
      + " out of bounds "
      + Tac::ToString( n ) };
    HandleAssert( str, sf );
  }
}

