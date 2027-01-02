#pragma once

#include "tac-examples/tac_examples.h"
#include "tac-std-lib/error/tac_error_handling.h"

namespace Tac
{
  struct ExampleStateMachine
  {
    static auto GetCurrExample() -> Example*;
    static void SetNextExample( int );
    static void ClearCurrExample();
    static auto GetCurrExampleIndex() -> int;
    static void Update( Errors& );
  };
} // namespace Tac
