#include "tac_meta_fn.h" // self-inc

//#include "tac-engine-core/os/tac_os.h"

namespace Tac
{
  auto MetaFn::Name() const -> const char*                { return mName; }
  auto MetaFn::RetType() const -> const MetaType*         { return mFnSig.RetType(); }
  auto MetaFn::ArgType( int i ) const -> const MetaType*  { return mFnSig.ArgType( i ); }
  auto MetaFn::ArgCount() const -> int                    { return mFnSig.ArgCount(); }
  void MetaFn::Apply( Variable ret, Variable* args, int argCount )
  {
    mApplyWrapper( mFn, ret, args, argCount );
  }
} // namespace Tac
