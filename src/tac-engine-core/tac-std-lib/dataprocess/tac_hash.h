#pragma once

#include "tac-std-lib/tac_ints.h"

#include <type_traits> // std::underlying_type_t

namespace Tac { struct StringView; struct String; }// struct AssetPathString; }

namespace Tac
{
  using HashValue = u32;

  auto Hash( i32 ) -> HashValue;
  auto Hash( u32 ) -> HashValue;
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
    return Hash( ( std::underlying_type_t< T > )t ); // enums
  }

  auto Hash( HashValue, HashValue ) -> HashValue;

} // namespace Tac
