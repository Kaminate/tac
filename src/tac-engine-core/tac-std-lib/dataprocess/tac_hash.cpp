#include "tac_hash.h" // self-inc

//#include "tac-std-lib/containers/tac_array.h"
//#include "tac-engine-core/asset/tac_asset.h"
#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/string/tac_string_view.h"

namespace Tac
{
  // -----------------------------------------------------------------------------------------------

  static auto HashCombine( HashValue a, HashValue b ) -> HashValue
  {
    return 37 * a + b;
  }

}

  // -----------------------------------------------------------------------------------------------

  auto Tac::Hashu32( u32 val ) -> Tac::HashValue
  {
    return 37 * val;
  }

  auto Tac::Hashu64( u64 val ) -> Tac::HashValue
  {
    const HashValue h0{ ( HashValue )( val >> 4 ) };
    const HashValue h1{ ( HashValue )( val & 0xff ) };
    return Hash( h0, h1 );
  }

  auto Tac::Hash( int val ) -> Tac::HashValue
  {
    return ( HashValue )( 37 * val );
  }

  auto Tac::Hash( u64 val ) -> Tac::HashValue
  {
    return Hashu64( val );
  }

  auto Tac::Hash( const char* s ) -> Tac::HashValue
  {
    Hasher h;
    while( char c = *s++ )
      h.Eat( c );
    return h;
  }

  auto Tac::Hash( const char* s, int n) -> Tac::HashValue
  {
    Hasher h;
    for( int i{}; i < n; ++i )
      h.Eat( s[ i ] );
    return h;
  }

  //HashValue Hash( int i )
  //{
  //  return Hash( ( HashValue )i );
  //}

  auto Tac::Hash( const StringView s) -> Tac::HashValue { return Hash( s.data(), s.size() ); }
  auto Tac::Hash( const String& s) -> Tac::HashValue     { return Hash( s.data(), s.size() ); }

  auto Tac::Hash( HashValue* v, int n) -> Tac::HashValue
  {
    Hasher h;
    for( int i{}; i < n; ++i )
      h.Eat( v[i] );
    return h;
  }

  auto Tac::Hash( HashValue a ) -> Tac::HashValue
  {
    // you know, if our input is already hashed, there's no point in hashing it further.
    // but if our input is just a normal u32, then we should hash it, right?
    //
    // so maybe HashValue should be a struct{ u32 } instead of a typedef, so that we can
    // differentiate hashed vs unhashed u32s.
    return a;
  }

  auto Tac::Hash( HashValue a, HashValue b) -> Tac::HashValue
  {
    return HashCombine( a, b );
  }

  auto Tac::Hash( HashValue a, HashValue b, HashValue c ) -> Tac::HashValue
  {
    Hasher h;
    h.Eat( a );
    h.Eat( b );
    h.Eat( c );
    return h;
  }

  auto Tac::Hash( HashValue a, HashValue b, HashValue c, HashValue d ) -> Tac::HashValue
  {
    Hasher h;
    h.Eat( a );
    h.Eat( b );
    h.Eat( c );
    h.Eat( d );
    return h;
  }

  auto Tac::Hash( HashValue a, HashValue b, HashValue c, HashValue d, HashValue e) -> Tac::HashValue
  {
    Hasher h;
    h.Eat( a );
    h.Eat( b );
    h.Eat( c );
    h.Eat( d );
    h.Eat( e );
    return h;
  }

  namespace Tac
  {

  // -----------------------------------------------------------------------------------------------
  void Hasher::Eat( HashValue v )
  {
    mHashValue = HashCombine( mHashValue, v );
  }

  Hasher::operator HashValue() const
  {
    return mHashValue;
  }
  // -----------------------------------------------------------------------------------------------

  // this shouldnt exist here?
  //HashValue Hash( const AssetPathString& s)
  //{
  //  return Hash( s.data(), s.size() );
  //}

} // namespace Tac
