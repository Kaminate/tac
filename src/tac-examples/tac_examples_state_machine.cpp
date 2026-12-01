#include "tac-examples/tac_examples.h"
#include "tac-examples/tac_examples_state_machine.h"
#include "tac-examples/tac_examples_registry.h"
#include "tac-std-lib/memory/tac_memory.h"
#include "tac-engine-core/graphics/debug/tac_debug_3d.h"

namespace Tac
{
  static int                       sExampleIndexCurr = -1;
  static int                       sExampleIndexNext = -1;
  static UniquePtr< Example >      sCurrExample;

  auto GetCurrExample() -> Example*
  {
    return sCurrExample;
  }


  void SetNextExample( int i )
  {
    i += GetExampleCount();
    i %= GetExampleCount();
    sExampleIndexNext = i;
  }

  void ExampleStateMachineUnint()
  {
    sCurrExample.clear();
  }

  auto GetCurrExampleIndex() -> int
  {
    return sExampleIndexCurr;
  }

  void ExampleStateMachineUpdate( Errors& errors )
  {
    if( ExampleIndexValid( sExampleIndexNext ) && sExampleIndexNext != sExampleIndexCurr )
    {
      sCurrExample.clear();

      sExampleIndexCurr = sExampleIndexNext;

      sCurrExample = CreateExample( sExampleIndexCurr );
      sCurrExample->mName = GetExampleName( sExampleIndexCurr );
    }

    if( sCurrExample )
    {
      sCurrExample->mWorld->mDebug3DDrawData->Clear();
      TAC_CALL( sCurrExample->Update( errors ) );
    }
  }


} // namespace Tac
