#pragma once

#include "tac-std-lib/meta/tac_meta.h" // GetMetaType< T >
#include "tac-std-lib/containers/tac_vector.h"
#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/dataprocess/tac_json.h"

namespace Tac
{

  template< typename T >
  struct MetaVectorT : public MetaType
  {
    auto GetName() const -> const char* override
    {
      static const String sName{ String() + "Vector<" + GetMetaType< T >().GetName() + ">" };
      return sName.c_str();
    }
    auto GetSizeOf() const -> int override                     { return sizeof( Vector< T > ); }
    auto ToString( const void* ) const -> String override      { TAC_ASSERT_INVALID_CODE_PATH; return ""; }
    auto ToNumber( const void* ) const -> float override       { TAC_ASSERT_INVALID_CODE_PATH; return 0; }
    void Cast( CastParams ) const override                     { TAC_ASSERT_UNIMPLEMENTED; }
    void JsonSerialize( dynmc Json* json, const void* v) const override
    {
      const MetaType& metaT{ GetMetaType< T >() };
      const Vector< T >& ts{ *( Vector< T >* )v };
      json->Clear();
      for( const T& t : ts )
        metaT.JsonSerialize( json->AddChild(), &t );
    }
    void JsonDeserialize( const Json* json, dynmc void* v) const override
    {
      const MetaType& metaT{ GetMetaType< T >() };
      dynmc Vector< T >& ts{ *( Vector< T >* )v };
      ts.clear();
      const int n{json->mArrayElements.size()};
      ts.resize( n );
      for( int i{}; i < n; ++i )
        metaT.JsonDeserialize( json->mArrayElements[ i ], &ts[ i ] );
    }
    void Copy( CopyParams params ) const override
    {
      Vector< T >* dst{ ( Vector< T >* )params.mDst };
      Vector< T >* src{ ( Vector< T >* )params.mSrc };
      *dst = *src;
    }

    static auto Instance() -> MetaVectorT<T>&
    {
      static MetaVectorT<T> sInstance;
      return sInstance;
    }
  };

  template< typename T >
  auto GetMetaType( Vector< T >& ) -> const MetaType&
  {
    return MetaVectorT< T >::Instance();
  }

} // namespace Tac

