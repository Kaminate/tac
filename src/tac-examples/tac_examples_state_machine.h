#pragma once

#include "tac-examples/tac_examples.h"
#include "tac-std-lib/error/tac_error_handling.h"

namespace Tac
{
  auto GetCurrExample() -> Example*;
  void     SetNextExample( int );
  void     ExampleStateMachineUnint();
  auto GetCurrExampleIndex() -> int;
  void     ExampleStateMachineUpdate( Errors& );
} // namespace Tac
