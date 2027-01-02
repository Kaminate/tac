#include "tac_hash.h" // self-inc

#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/string/tac_string_view.h"

auto Tac::Hash( i32 val ) -> Tac::HashValue { return Hash( ( u32 )val ); }

auto Tac::Hash( u32 val ) -> Tac::HashValue
{
  // murmur3 finalizer. Map and Set mask off the low bits, so every input bit must affect them
  val ^= val >> 16;
  val *= 0x85ebca6b;
  val ^= val >> 13;
  val *= 0xc2b2ae35;
  val ^= val >> 16;
  return val;
}

auto Tac::Hash( u64 val ) -> Tac::HashValue
{
  // Two multiply rounds, so that evenly spaced keys (ie: aligned pointers) spread out in the low bits
  val ^= val >> 32;
  val *= 0x9E3779B97F4A7C15;
  val ^= val >> 29;
  val *= 0xBF58476D1CE4E5B9;
  return ( HashValue )( val >> 32 );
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
