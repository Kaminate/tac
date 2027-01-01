#pragma once

#include "tac-std-lib/meta/tac_meta.h"
#include "tac-std-lib/meta/tac_meta_decl.h"
#include "tac-std-lib/meta/tac_meta_impl.h"
#include "tac-std-lib/meta/tac_meta_type.h"
#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/string/tac_string_view.h"
#include "tac-std-lib/containers/tac_fixed_vector.h"
#include "tac-std-lib/containers/tac_vector.h"

namespace Tac
{
  template< typename T, auto M >
  auto MemberAccessor( void* obj ) -> void*
  {
    return &( static_cast< T* >( obj )->*M );
  }

  struct MetaMember
  {
    // Address of this member inside obj, which must point to the composite type
    auto Get( dynmc void* obj ) const -> dynmc void*  { return mAccessor( obj ); }
    auto Get( const void* obj ) const -> const void*  { return mAccessor( const_cast< void* >( obj ) ); }

    using MemberAccessorFn = void* ( * )( void* );

    StringView            mName     {};
    MemberAccessorFn      mAccessor {};
    const MetaType*       mMetaType {};
  };

#define TAC_META_MEMBER( T, M )                                                                    \
  Tac::MetaMember                                                                                  \
  {                                                                                                \
    .mName     { #M },                                                                             \
    .mAccessor { &Tac::MemberAccessor< T, &T::M > },                                               \
    .mMetaType { &Tac::GetMetaType< decltype( T::M ) >() },                                        \
  }

  struct MetaCompositeType : public MetaType
  {
    struct JsonOptions
    {
      void Skip( StringView name ) { mSkip.push_back( name ); }
      FixedVector< StringView, 10 > mSkip {};
    };

    MetaCompositeType() = default;
    auto GetName() const -> const char* override;
    void SetName( const char* );
    void SetSize( int );
    void AddMetaMember( MetaMember );
    auto GetSizeOf() const -> int override;
    auto ToString( const void* ) const -> String override;
    auto ToNumber( const void* ) const -> float override;
    void Cast( CastParams ) const override;
    auto GetMember( int ) const -> const MetaMember&;
    auto GetMemberCount() const -> int;
    auto FindMember( StringView ) const -> const MetaMember*;
    void JsonSerialize( Json* json, const void* v ) const override;
    void JsonDeserialize( const Json* json, void* v ) const override;
    void JsonSerialize( Json* json, const void* v, const JsonOptions& ) const;
    void JsonDeserialize( const Json* json, void* v, const JsonOptions& ) const;
    bool Equals( const void*, const void* ) const override;
    void Copy( CopyParams ) const override;

  protected:
    Vector< MetaMember >  mMetaVars {};
    const char*           mName     {};
    int                   mSize     {};
  };

#define TAC_REQUIRE_SEMICOLON           void missing_semicolon()

  // The macros
  // - TAC_META_REGISTER_COMPOSITE_BEGIN
  // - TAC_META_REGISTER_COMPOSITE_MEMBER
  // - TAC_META_REGISTER_COMPOSITE_END
  // are used to overload GetMetaType(const T&) to be used by GetMetaType<T>()

// Step 1 of 3: Open GetMetaType( const T& ), and the ctor of a struct inside it
#define TAC_META_REGISTER_COMPOSITE_BEGIN( T )                                                     \
  TAC_META_DECL( T )                                                                               \
  {                                                                                                \
    struct Meta : public Tac::MetaCompositeType                                                    \
    {                                                                                              \
      using BaseType = T;                                                                          \
      Meta()                                                                                       \
      {                                                                                            \
        MetaCompositeType::SetName( #T );                                                          \
        MetaCompositeType::SetSize( sizeof( T ) );                                                 \
        TAC_REQUIRE_SEMICOLON


// Step 2 of 3: Define a vector of metamembers
#define TAC_META_REGISTER_COMPOSITE_MEMBER( M )                                                    \
        MetaCompositeType::AddMetaMember( TAC_META_MEMBER( BaseType, M ) );                        \
        TAC_REQUIRE_SEMICOLON

// Step 3 of 3
#define TAC_META_REGISTER_COMPOSITE_END( T )                                                       \
      }                                                                                            \
    };                                                                                             \
    static const Meta sMeta;                                                                       \
    return sMeta;                                                                                  \
  }                                                                                                \
  TAC_REQUIRE_SEMICOLON


} // namespace Tac

