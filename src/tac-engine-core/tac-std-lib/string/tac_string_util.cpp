#include "tac_string_util.h" // self-inc

#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/string/tac_string_view.h"
//#include "tac-engine-core/os/tac_os.h"

bool Tac::IsLower( char c ) { return c >= 'a' && c <= 'z'; }
bool Tac::IsUpper( char c ) { return c >= 'A' && c <= 'Z'; }
char Tac::ToLower( char c ) { return IsUpper( c ) ? c + ( 'a' - 'A' ) : c; } // note: 'a' - 'A' == 32
char Tac::ToUpper( char c ) { return IsLower( c ) ? c - ( 'a' - 'A' ) : c; }

auto Tac::ToLower( const StringView str ) -> String
{
  String result;
  for( char c : str )
    result += ToLower( c );
  return result;
}

bool Tac::IsAscii( const StringView s )
{
  for( char c : s )
  {
    auto u{ static_cast< unsigned char >( c ) };
    if( u >= 128 )
      return false;
  }

  return true;
}

