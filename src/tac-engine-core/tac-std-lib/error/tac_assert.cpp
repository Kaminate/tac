#include "tac_assert.h" // self-inc

#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/dataprocess/tac_log.h"
#include "tac-std-lib/containers/tac_vector.h"

#include <cstdlib> // std::_Exit

namespace Tac
{
  static Vector< AssertFns::Callback > sCallbacks {};

  static void Report( StringView kind, StringView message, StackFrame sf )
  {
    const String str{ String()
      + kind + " FAILED( " + message + " ) "
      + "in " + sf.Stringify() };
    LogApi::LogMessagePrintLine( str, LogApi::kError );

    for( AssertFns::Callback cb : sCallbacks )
      cb( str );
  }

  void AssertFns::AddAssertCallback( Callback cb ) { sCallbacks.push_back( cb ); }

  void AssertFns::HandleAssert( StringView message, StackFrame sf )
  {
    Report( "ASSERT", message, sf );
    std::_Exit( -1 ); // Doesn't run static dtors or show dialogs like std::exit/std::abort
  }

  void AssertFns::HandleVerifyFailed( StringView message, StackFrame sf )
  {
    Report( "VERIFY", message, sf );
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

