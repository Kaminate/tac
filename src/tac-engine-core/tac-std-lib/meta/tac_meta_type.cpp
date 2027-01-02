#include "tac_meta_type.h"

#include "tac-std-lib/error/tac_assert.h"

namespace Tac
{
  void MetaType::Read( ReadStream*, dynmc void* ) const
  {
    TAC_ASSERT_UNIMPLEMENTED;
  }

  void MetaType::Write( WriteStream*, const void* ) const
  {
    TAC_ASSERT_UNIMPLEMENTED;
  }

  bool MetaType::Equals( const void*, const void* ) const
  {
    TAC_ASSERT_UNIMPLEMENTED;
    return false;
  }

  void MetaType::Copy( CopyParams ) const
  {
    TAC_ASSERT_UNIMPLEMENTED;
  }

} // namespace Tac

