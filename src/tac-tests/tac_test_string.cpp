#include "tac_tests.h"

#include "tac-std-lib/algorithm/tac_algorithm.h"
#include "tac-std-lib/containers/tac_vector.h"
#include "tac-std-lib/dataprocess/tac_hash.h"
#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/string/tac_string_view.h"
#include "tac-std-lib/string/tac_codepoint.h"
#include "tac-std-lib/string/tac_short_fixed_string.h"

void Tac::StringUnitTest()
{
  // Floating point ToString is the shortest text that parses back to the same value
  {
    TAC_ASSERT( ToString( 3.0 ) == "3" );
    TAC_ASSERT( ToString( -0.5 ) == "-0.5" );
    TAC_ASSERT( ToString( 0.1 ) == "0.1" );
    TAC_ASSERT( ToString( 0.1f ) == "0.1" );
    TAC_ASSERT( ToString( 0.0005 ) == "5e-04" ); // Scientific when that's shorter
    TAC_ASSERT( ToString( 0.005 ) == "0.005" );
    TAC_ASSERT( ToString( 1e20 ) == "1e+20" );
  }

  // Strings are hashed with FNV-1a
  {
    TAC_ASSERT( Hash( "a" ) == 0xe40c292c );
    TAC_ASSERT( Hash( "foobar" ) == 0xbf9cf968 );
    TAC_ASSERT( Hash( StringView( "foobar" ) ) == Hash( "foobar" ) );
    TAC_ASSERT( Hash( "texaz.png" ) != Hash( "texc0.png" ) );
    TAC_ASSERT( Hash( ( HashValue )1, ( HashValue )2 ) != Hash( ( HashValue )2, ( HashValue )1 ) );
    TAC_ASSERT( Hash( 5 ) == Hash( 5u ) );

    enum class SmallEnum { kFive = 5 };
    enum class BigEnum : u64 { kBig = ( u64 )1 << 40 };
    TAC_ASSERT( Hash( SmallEnum::kFive ) == Hash( 5 ) );
    TAC_ASSERT( Hash( BigEnum::kBig ) == Hash( ( u64 )1 << 40 ) );

    TAC_ASSERT( Hash( ( u64 )1 << 40 ) != Hash( ( u64 )1 << 41 ) );
  }

  // ToShortFixedString matches ToString, without allocating
  {
    TAC_ASSERT( StringView( ToShortFixedString( 0 ) ) == "0" );
    TAC_ASSERT( StringView( ToShortFixedString( -42 ) ) == "-42" );
    TAC_ASSERT( StringView( ToShortFixedString( 4000000000u ) ) == "4000000000" );
    TAC_ASSERT( StringView( ToShortFixedString( ( unsigned long long )-1 ) ) == "18446744073709551615" );
    TAC_ASSERT( StringView( ToShortFixedString( 0.1f ) ) == "0.1" );
    TAC_ASSERT( StringView( ToShortFixedString( -1.5e300 ) ) == "-1.5e+300" );

    const ShortFixedString s{ ToShortFixedString( 123 ) };
    TAC_ASSERT( s.size() == 3 && s.data()[ 3 ] == '\0' ); // null terminated

    const ShortFixedString msg{ ShortFixedString::Concat( "n=", ToShortFixedString( 7 ), "!" ) };
    TAC_ASSERT( StringView( msg ) == "n=7!" );
  }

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

  // move ctor steals a heap buffer
  {
    String a { kLong };
    const char* buf { a.mStr };
    String b { move( a ) };
    TAC_ASSERT( b.mStr == buf );
    TAC_ASSERT( b == kLong );
    TAC_ASSERT( a.empty() && a.mStr == a.mSSOBuffer && a.c_str()[ 0 ] == '\0' );
    a += "reuse";
    TAC_ASSERT( a == String( "reuse" ) );
  }

  // move ctor copies a sso string
  {
    String a { kShort };
    String b { move( a ) };
    TAC_ASSERT( b == kShort && b.mStr == b.mSSOBuffer );
    TAC_ASSERT( a.empty() );
  }

  // move assign over a heap buffer, from heap and from sso
  {
    String a { kLong };
    String b { kLong };
    b += "!";
    const char* buf { a.mStr };
    b = move( a );
    TAC_ASSERT( b.mStr == buf && b == kLong );
    TAC_ASSERT( a.empty() );

    String c { kShort };
    b = move( c );
    TAC_ASSERT( b == kShort );
    TAC_ASSERT( c.empty() );
  }

  // self move assign
  {
    String a { kLong };
    String& ref { a };
    a = move( ref );
    TAC_ASSERT( a == kLong );
  }

  // Vector growth moves its Strings
  {
    Vector< String > v;
    for( int i {}; i < 100; ++i )
      v.push_back( kLong + ToString( i ) );
    for( int i {}; i < 100; ++i )
      TAC_ASSERT( v[ i ] == kLong + ToString( i ) );
  }

  // pop_back
  {
    String s { "abc" };
    s.pop_back();
    TAC_ASSERT( s == String( "ab" ) && s.c_str()[ 2 ] == '\0' );
  }

  // const begin/end
  {
    const String& s { kShort };
    const char* b { s.begin() };
    const char* e { s.end() };
    TAC_ASSERT( e - b == 2 );
  }

  // EncodeUTF8, at the edges of each byte count
  {
    struct Case { Codepoint mCodepoint; StringView mUTF8; };
    const Case cases[]
    {
      { 0x24,     "\x24" },
      { 0x7f,     "\x7f" },
      { 0x80,     "\xc2\x80" },
      { 0xe9,     "\xc3\xa9" },
      { 0x7ff,    "\xdf\xbf" },
      { 0x800,    "\xe0\xa0\x80" },
      { 0x20ac,   "\xe2\x82\xac" },
      { 0xffff,   "\xef\xbf\xbf" },
      { 0x10000,  "\xf0\x90\x80\x80" },
      { 0x1f600,  "\xf0\x9f\x98\x80" },
      { 0x10ffff, "\xf4\x8f\xbf\xbf" },
    };
    for( const Case& c : cases )
    {
      char bytes[ 4 ];
      const int n{ EncodeUTF8( c.mCodepoint, bytes ) };
      TAC_ASSERT( StringView( bytes, n ) == c.mUTF8 );
    }
  }
}
