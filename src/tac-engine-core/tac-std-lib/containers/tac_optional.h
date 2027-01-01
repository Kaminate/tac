#pragma once

#include "tac-std-lib/preprocess/tac_preprocessor.h" // dynmc
#include "tac-std-lib/error/tac_assert.h" // TAC_ASSERT

namespace Tac
{
  template < typename T >
  struct Optional
  {
    Optional() = default;
    Optional( T t )                              : mT( t ), mExist( true ) {}
    auto GetValue() dynmc -> dynmc T&            { TAC_ASSERT( mExist ); return mT; }
    auto GetValue() const -> const T&            { TAC_ASSERT( mExist ); return mT; }
    auto GetValueOr( T t ) const -> T            { return mExist ? mT : t; }
    bool HasValue() const                        { return mExist; }
    void SetValue( T t )                         {         mT = t; mExist = true; }
    explicit operator bool() const               { return mExist; }
    auto operator *() const -> T                 { TAC_ASSERT( mExist ); return mT; }
    auto operator ->() const -> const T*         { TAC_ASSERT( mExist ); return &mT; }
    auto operator ->() dynmc -> dynmc T*         { TAC_ASSERT( mExist ); return &mT; }
    bool operator == ( const T& t ) const        { return mExist && mT == t; }
    bool operator == ( const Optional& o ) const { return mExist == o.mExist && ( !mExist || mT == o.mT ); }
    void operator = ( const T& t )               { SetValue( t ); }
  private:
    T    mT     {};
    bool mExist {};
  };
}

