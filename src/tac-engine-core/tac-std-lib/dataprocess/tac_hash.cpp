#include "tac_hash.h" // self-inc

#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/string/tac_string_view.h"

auto Tac::Hashu32( u32 val ) -> Tac::HashValue
{
  return 37 * val;
}

auto Tac::Hashu64( u64 val ) -> Tac::HashValue
{
  return ( HashValue )( ( val * 0x9E3779B97F4A7C15 ) >> 32 ); // Fibonacci hash
}

auto Tac::Hash( int val ) -> Tac::HashValue
{
  return ( HashValue )( 37 * val );
}

auto Tac::Hash( u64 val ) -> Tac::HashValue
{
  return Hashu64( val );
}

auto Tac::Hash( const char* s ) -> Tac::HashValue { return Hash( StringView( s ) ); }

auto Tac::Hash( const char* s, int n) -> Tac::HashValue
{
  HashValue h{ 2166136261u }; // FNV-1a
  for( int i{}; i < n; ++i )
    h = ( h ^ ( u8 )s[ i ] ) * 16777619u;
  return h;
}

auto Tac::Hash( const StringView s) -> Tac::HashValue { return Hash( s.data(), s.size() ); }

auto Tac::Hash( const String& s) -> Tac::HashValue { return Hash( s.data(), s.size() ); }

auto Tac::Hash( HashValue a, HashValue b) -> Tac::HashValue
{
  const HashValue values[]{ a, b };
  return Hash( ( const char* )values, sizeof( values ) );
}
