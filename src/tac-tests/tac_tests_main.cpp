#include "tac_tests.h"

#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/string/tac_string_view.h"

#include <cstdio>

namespace Tac
{
  using TestFn = void ( * )( );
  struct TestCase
  {
    const char* mName {};
    TestFn      mFn   {};
  };

  static const TestCase sTests[]
  {
    { "TestString",        StringUnitTest },
    { "TestMemory",        MemoryUnitTest },
    { "TestList",          ListUnitTest },
    { "TestForwardList",   ForwardListUnitTest },
    { "TestMap",           MapUnitTest },
    { "TestSet",           SetUnitTest },
    { "TestFifoQueue",     FifoQueueUnitTest },
    { "TestVector",        VectorUnitTest },
    { "TestFrameMemory",   FrameMemoryUnitTest },
    { "TestStream",        StreamUnitTest },
    { "TestJsonString",    JsonStringUnitTest },
    { "TestJson",          JsonUnitTest },
    { "Testm2",            m2UnitTest },
    { "Testm3",            m3UnitTest },
    { "Testm4",            m4UnitTest },
    { "Testv3",            v3UnitTest },
    { "TestMetaVar",       MetaVarUnitTest },
    { "TestMetaComposite", MetaCompositeUnitTest },
    { "TestMetaFloat",     MetaFloatUnitTest },
    { "TestMetaFnSig",     MetaFnSigUnitTest },
    { "TestMetaFn",        MetaFnUnitTest },
    { "TestIdCollection",  IdCollectionUnitTest },
    { "TestSceneBVH",      SceneBVHUnitTest },
    { "TestWavefrontObj",  WavefrontObjUnitTest },
    { "TestMesh",          MeshUnitTest },
    { "TestPrefab",        PrefabUnitTest },
    { "TestComponentJson", ComponentJsonUnitTest },
    { "TestEntityDiff",    EntityDiffUnitTest },
    { "TestComponentPool", ComponentPoolUnitTest },
    { "TestEntityParent",  EntityParentUnitTest },
  };

  static const TestCase* sCurTest       {};
  static bool            sCurTestFailed {};
  static bool            sAnyTestFailed {};

  static void OnFailure( AssertFns::CallbackParams params )
  {
    if( sCurTest )
    {
      std::printf( "[FAIL] %s\n       %.*s\n", sCurTest->mName, params.mMsg.size(), params.mMsg.data() );
      std::fflush( stdout );
      sCurTestFailed = true;
      sAnyTestFailed = true;
    }
  }

  static void RunTest( const TestCase& test )
  {
    sCurTest = &test;
    sCurTestFailed = false;
    test.mFn();
    if( !sCurTestFailed )
      std::printf( "[PASS] %s\n", test.mName );
  }

  static auto FindTestCase( StringView name ) -> const TestCase*
  {
    for( const TestCase& test : sTests )
      if( name == StringView( test.mName ) )
        return &test;
    return nullptr;
  }

  static int RunTests( int argc, char** argv )
  {
    if( argc > 1 && StringView( argv[ 1 ] ) == StringView( "--list" ) )
    {
      for( const TestCase& test : sTests )
        std::printf( "%s\n", test.mName );
      return 0;
    }

    AssertFns::AddAssertCallback( OnFailure );

    if( argc > 1 )
    {
      if( const TestCase* testToRun{ FindTestCase( argv[ 1 ] ) } )
        RunTest( *testToRun );
      else
      {
        std::printf( "Test not found: %s\n", argv[ 1 ] );
        return 1;
      }
    }
    else
      for( const TestCase& test : sTests )
        RunTest( test );

    return sAnyTestFailed ? 1 : 0;
  }
}

int main( int argc, char** argv )
{
  return Tac::RunTests( argc, argv );
}
