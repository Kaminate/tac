#pragma once


#include "tac-std-lib/tac_ints.h"

//#include "tac-std-lib/tac_core.h"

namespace Tac { struct StringView; struct String; }// struct AssetPathString; }

namespace Tac
{
  using HashValue = u32;


  auto Hashu32( u32 ) -> HashValue;
  auto Hashu64( u64 ) -> HashValue;
  auto Hash( int ) -> HashValue;
  auto Hash( u64 ) -> HashValue;
  auto Hash( const char* ) -> HashValue;
  auto Hash( const char*, int ) -> HashValue;
  auto Hash( StringView ) -> HashValue;
  auto Hash( const String& ) -> HashValue;
  //HashValue Hash( const AssetPathString& ); // gross?

  template< typename T >
  auto Hash( T* t ) -> HashValue
  {
    return Hash( ( UPtr )t );
  }

  template< typename T >
  auto Hash( T t ) -> HashValue
  {
     //Cast if possible, ie from `int` or `enum`
    return Hashu32( ( HashValue )t );
    //return Hashu64( ( u64 )t );
  }

  auto Hash( HashValue*, int ) -> HashValue;
  auto Hash( HashValue ) -> HashValue;
  auto Hash( HashValue, HashValue ) -> HashValue;
  auto Hash( HashValue, HashValue, HashValue ) -> HashValue;
  auto Hash( HashValue, HashValue, HashValue, HashValue ) -> HashValue;
  auto Hash( HashValue, HashValue, HashValue, HashValue, HashValue ) -> HashValue;


  struct Hasher
  {
    void Eat( HashValue );
    operator HashValue() const;
    HashValue mHashValue {};
  };

} // namespace Tac
