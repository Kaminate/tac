#pragma once

#include "tac-std-lib/error/tac_stack_frame.h"
#include "tac-std-lib/string/tac_string_view.h"

namespace Tac
{
  struct AssertFns
  {
    struct CallbackParams
    {
      StringView mMsg     {};
      bool       mIsFatal {};
    };

    using Callback = void( * )( CallbackParams );
    static void HandleAssert( StringView, StackFrame );
    static void HandleAssertCase( const char*, int, StackFrame );
    static void HandleAssertIndex( unsigned, unsigned, StackFrame );
    static void HandleVerifyFailed( StringView, StackFrame );
    static void AddAssertCallback( Callback );

    template< typename T >
    static auto HandleVerify( T&& t, const char* str, StackFrame sf ) { if( !t ) HandleVerifyFailed( str, sf ); return t; }
  };
}

#define TAC_ASSERT_CRITICAL( msg )      Tac::AssertFns::HandleAssert( msg, TAC_STACK_FRAME )
#define TAC_ASSERT( exp )               do{ if( !( exp ) ) TAC_ASSERT_CRITICAL( #exp ); } while( false )
#define TAC_ASSERT_INVALID_CODE_PATH    TAC_ASSERT_CRITICAL( "Invalid code path!" )
#define TAC_ASSERT_UNIMPLEMENTED        TAC_ASSERT_CRITICAL( "Unimplemented!" )
#define TAC_ASSERT_DEPRECATED           TAC_ASSERT_CRITICAL( "Deprecated!" )
#define TAC_ASSERT_MSG( exp, msg )      do{ if( !( exp ) ) TAC_ASSERT_CRITICAL( msg ); } while( false )
#define TAC_ASSERT_RANGE( foos )        do{ for( const auto& foo : foos ) TAC_ASSERT_MSG( foo, #foos ); } while( false )
#define TAC_ASSERT_INVALID_CASE( v )    Tac::AssertFns::HandleAssertCase( #v, ( int )v, TAC_STACK_FRAME )
#define TAC_ASSERT_INDEX( i, n )        do{                                                               \
                                          const auto ii{ ( unsigned )( i ) };                             \
                                          const auto nn{ ( unsigned )( n ) };                             \
                                          if( !( ii < nn ) )                                              \
                                            Tac::AssertFns::HandleAssertIndex( ii, nn, TAC_STACK_FRAME ); \
                                        } while( false )
#define TAC_VERIFY( x )                 Tac::AssertFns::HandleVerify( x, #x, TAC_STACK_FRAME )

