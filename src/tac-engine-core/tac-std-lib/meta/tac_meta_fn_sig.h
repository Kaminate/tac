#pragma once

#include "tac-std-lib/meta/tac_meta.h"
#include "tac-std-lib/containers/tac_array.h"

namespace Tac
{
  class MetaFnSig
  {
  public:
    template< typename Ret >
    MetaFnSig( Ret( *fn )( ) )
    {
      mRet = &GetMetaType< Ret >();
    }

    template< typename Ret, typename A0 >
    MetaFnSig( Ret( *)( A0 ) )
    {
      static Array sArgs{ &GetMetaType< A0 >() };
      mRet = &GetMetaType< Ret >();
      mArgs = sArgs.data();
      mArgCount = sArgs.size();
    }

    template< typename Ret, typename A0, typename A1 >
    MetaFnSig( Ret( *)( A0, A1 ) )
    {
      static Array sArgs
      {
        &GetMetaType< A0 >(),
        &GetMetaType< A1 >()
      };
      mRet = &GetMetaType< Ret >();
      mArgs = sArgs.data();
      mArgCount = sArgs.size();
    }

    auto RetType() const -> const MetaType*        { return mRet; }
    auto ArgType( int i ) const -> const MetaType* { return mArgs[ i ]; }
    auto ArgCount() const -> int       { return mArgCount; }
  private:
    const MetaType*  mRet      {};
    const MetaType** mArgs     {};
    int              mArgCount {};
  };

  void MetaFnSigUnitTest();
}

