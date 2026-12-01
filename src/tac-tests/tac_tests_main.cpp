// Runs the engine's XxxUnitTest() functions. Returns nonzero if any TAC_ASSERT fails.
// Run with: ctest --test-dir build_vs2026 -C Debug --output-on-failure

#include "tac_tests.h"

#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/string/tac_string_view.h"

#include <cstdio>

namespace Tac
{
  static struct
  {
    int    mAssertCount {};
    String mAssertMsg   {};
  } sCurTestData;

  static void OnAssert( StringView message )
  {
    if( !sCurTestData.mAssertCount++ )
      sCurTestData.mAssertMsg = message;
  }

  using TestFn = void ( * )( );
  struct TestCase
  {
    const char* mName {};
    TestFn      mFn   {};
  };

  static const TestCase sTests[]
  {
    { "String",        StringUnitTest },
    { "List",          ListUnitTest },
    { "ForwardList",   ForwardListUnitTest },
    { "Map",           MapUnitTest },
    { "Set",           SetUnitTest },
    { "FifoQueue",     FifoQueueUnitTest },
    { "m2",            m2UnitTest },
    { "m3",            m3UnitTest },
    { "v3",            v3UnitTest },
    { "MetaVar",       MetaVarUnitTest },
    { "MetaComposite", MetaCompositeUnitTest },
    { "MetaFnSig",     MetaFnSigUnitTest },
    { "MetaFn",        MetaFnUnitTest },
    { "IdCollection",  IdCollectionUnitTest },
  };

  int RunTests()
  {
    AssertFns::AddAssertCallback( OnAssert );
    AssertFns::SetExitOnAssert( false );

    int failedTestCount {};
    for( const TestCase& test : sTests )
    {
      sCurTestData = {};
      test.mFn();

      if( !sCurTestData.mAssertCount )
      {
        std::printf( "[PASS] %s\n", test.mName );
        continue;
      }

      ++failedTestCount;
      std::printf( "[FAIL] %s (%d assert%s)\n       %s\n",
                   test.mName,
                   sCurTestData.mAssertCount,
                   sCurTestData.mAssertCount == 1 ? "" : "s",
                   sCurTestData.mAssertMsg.c_str() );
    }

    std::printf( "%d/%d passed\n",
                 ( int )TAC_ARRAY_SIZE( sTests ) - failedTestCount,
                 ( int )TAC_ARRAY_SIZE( sTests ) );
    return failedTestCount;
  }
}

int main()
{
  return Tac::RunTests();
}
