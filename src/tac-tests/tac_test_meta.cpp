#include "tac_tests.h"

#include "tac-std-lib/containers/tac_array.h"
#include "tac-std-lib/dataprocess/tac_json.h"
#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/meta/tac_meta.h"
#include "tac-std-lib/meta/tac_meta_composite.h"
#include "tac-std-lib/meta/tac_meta_fn.h"
#include "tac-std-lib/meta/tac_meta_fn_sig.h"
#include "tac-std-lib/meta/tac_meta_var.h"
#include "tac-std-lib/string/tac_string_view.h"

namespace Tac
{
  struct MetaCompositeTestStruct
  {
    int   foo;
    float bar;
  };

  TAC_META_REGISTER_COMPOSITE_BEGIN( MetaCompositeTestStruct );
  TAC_META_REGISTER_COMPOSITE_MEMBER( foo );
  TAC_META_REGISTER_COMPOSITE_MEMBER( bar );
  TAC_META_REGISTER_COMPOSITE_END( MetaCompositeTestStruct );

  static auto TestDouble( int i ) -> int          { return i * 2; }
  static auto TestAdd( int i, float f ) -> int    { return i + ( int )f; }
  static MetaFn sTestDoubleMeta( "TestDouble", TestDouble );
  static MetaFn sTestAddMeta( "TestAdd", TestAdd );

  static auto FindMetaVar( StringView name ) -> const MetaVar*
  {
    for( const MetaVar* var : MetaVar::Range() )
      if( StringView( var->mName ) == name )
        return var;
    return nullptr;
  }
}

void Tac::MetaVarUnitTest()
{
  int i { 42 };
  float f { 123.456f };
  TAC_META_REGISTER_VAR( i );
  TAC_META_REGISTER_VAR( f );

  const MetaVar* metaI { FindMetaVar( "i" ) };
  const MetaVar* metaF { FindMetaVar( "f" ) };
  TAC_ASSERT( metaI && metaI->mAddr == &i && &metaI->mType == &GetMetaType< int >() );
  TAC_ASSERT( metaF && metaF->mAddr == &f && &metaF->mType == &GetMetaType< float >() );
}

void Tac::MetaCompositeUnitTest()
{
  const MetaCompositeType& metaStruct{
    ( const MetaCompositeType& )GetMetaType< MetaCompositeTestStruct >() };
  TAC_ASSERT( StringView( metaStruct.GetName() ) == StringView( "MetaCompositeTestStruct" ) );
  TAC_ASSERT( metaStruct.GetSizeOf() == sizeof( MetaCompositeTestStruct ) );
  TAC_ASSERT( metaStruct.GetMemberCount() == 2 );

  MetaCompositeTestStruct obj{};
  const MetaMember& foo { metaStruct.GetMember( 0 ) };
  const MetaMember& bar { metaStruct.GetMember( 1 ) };
  TAC_ASSERT( foo.mName == StringView( "foo" ) );
  TAC_ASSERT( bar.mName == StringView( "bar" ) );
  TAC_ASSERT( foo.mMetaType == &GetMetaType< int >() );
  TAC_ASSERT( bar.mMetaType == &GetMetaType< float >() );
  TAC_ASSERT( foo.Get( &obj ) == &obj.foo );
  TAC_ASSERT( bar.Get( &obj ) == &obj.bar );
}

void Tac::MetaFloatUnitTest()
{
  const MetaType& metaFloat{ GetMetaType< float >() };

  // Floats survive JsonSerialize -> JsonDeserialize exactly
  const float values[]{ 0, 0.1f, 1.0f / 3.0f, -2.5f, 1e-30f, 3e38f, 16777217.0f };
  for( float value : values )
  {
    Json json;
    metaFloat.JsonSerialize( &json, &value );
    float roundTripped{};
    metaFloat.JsonDeserialize( &json, &roundTripped );
    TAC_ASSERT( roundTripped == value );
  }

  // 0.1f is written as 0.1, not as its exact value 0.10000000149011612
  float tenth{ 0.1f };
  Json json;
  metaFloat.JsonSerialize( &json, &tenth );
  TAC_ASSERT( json.Stringify() == "0.1" );
  TAC_ASSERT( metaFloat.ToString( &tenth ) == "0.1" );
}

void Tac::MetaFnSigUnitTest()
{
  const MetaFnSig doubleSig( TestDouble );
  TAC_ASSERT( doubleSig.RetType() == &GetMetaType< int >() );
  TAC_ASSERT( doubleSig.ArgCount() == 1 );
  TAC_ASSERT( doubleSig.ArgType( 0 ) == &GetMetaType< int >() );

  const MetaFnSig addSig( TestAdd );
  TAC_ASSERT( addSig.RetType() == &GetMetaType< int >() );
  TAC_ASSERT( addSig.ArgCount() == 2 );
  TAC_ASSERT( addSig.ArgType( 0 ) == &GetMetaType< int >() );
  TAC_ASSERT( addSig.ArgType( 1 ) == &GetMetaType< float >() );
}

void Tac::MetaFnUnitTest()
{
  // Apply a plain function pointer
  {
    int ret {};
    int arg { 5 };
    Variable argVar( arg );
    Apply( TestDouble, Variable( ret ), &argVar, 1 );
    TAC_ASSERT( ret == 10 );
  }

  // Apply through a MetaFn
  {
    int ret {};
    int arg { 6 };
    Variable argVar( arg );
    sTestDoubleMeta.Apply( Variable( ret ), &argVar, 1 );
    TAC_ASSERT( ret == 12 );
    TAC_ASSERT( StringView( sTestDoubleMeta.Name() ) == StringView( "TestDouble" ) );
  }

  // Apply with 2 args of different types
  {
    int ret {};
    int arg0 { 10 };
    float arg1 { 123.456f };
    Array args{ Variable( arg0 ), Variable( arg1 ) };
    sTestAddMeta.Apply( Variable( ret ), args.data(), args.size() );
    TAC_ASSERT( ret == 133 );
    TAC_ASSERT( sTestAddMeta.ArgCount() == 2 );
  }
}
