#include "tac_tests.h"

#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/string/tac_string_view.h"

void Tac::StringUnitTest()
{
  // Too big to fit inside the sso buffer
  const String kLong{ []()
  {
    String s;
    while( s.size() < String::ssocapacity )
      s += "hello world ";
    TAC_ASSERT( s.mStr != s.mSSOBuffer );
    return s;
  }( ) };

  const String kShort { "ab" };
  TAC_ASSERT( kShort.mStr == kShort.mSSOBuffer );

  // append from itself (sso buffer)
  {
    String s { kShort };
    s.append( s.c_str(), s.size() );
    TAC_ASSERT( s == String( "abab" ) );
    TAC_ASSERT( s.mStr == s.mSSOBuffer );
  }

  // append from itself, forcing a reallocation each time
  {
    String s { "0123456789" };
    for( int i {}; i < 6; ++i )
      s.append( s );
    TAC_ASSERT( s.size() == 10 * 64 );
    for( int i {}; i < s.size(); ++i )
      TAC_ASSERT( s[ i ] == '0' + i % 10 );
  }

  // append a suffix of itself
  {
    String s { kLong };
    const int n { s.size() };
    s.append( s.c_str() + 6, 5 );
    TAC_ASSERT( s.size() == n + 5 );
    TAC_ASSERT( StringView( s.c_str() + n, 5 ) == StringView( "world" ) );
  }

  // assign from itself (overlapping)
  {
    String s { kLong };
    s.assign( s.c_str() + 6, 5 );
    TAC_ASSERT( s == String( "world" ) );
  }

  // growth
  {
    String s;
    for( int i {}; i < 1000; ++i )
      s += ( char )( 'a' + i % 26 );
    TAC_ASSERT( s.size() == 1000 );
    TAC_ASSERT( s[ 999 ] == 'a' + 999 % 26 );
  }
}
