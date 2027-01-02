#pragma once

#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/string/tac_string_view.h"
#include "tac-std-lib/containers/tac_vector.h"
#include "tac-std-lib/containers/tac_span.h"
#include "tac-std-lib/error/tac_stack_frame.h"

#undef GetMessage

namespace Tac
{
  struct Errors
  {
    enum Flags
    {
      kNone        = 0b0000,
      kDebugBreaks = 0b0001,
    };

    Errors( Flags = kNone );

    explicit operator bool() const;

    bool empty() const;
    void clear();
    auto GetFrames() const -> Span< const StackFrame >;
    auto GetMessage() const -> StringView;
    auto ToString() const -> String;

    void Raise( StringView, StackFrame ); // Should only be called from macros in this file
    void Propagate( StackFrame );         // Should only be called from macros in this file

  private:

    String               mMessage {};
    Vector< StackFrame > mFrames  {};
    Flags                mFlags   {};
    bool                 mBroken  {};
  };

} // namespace Tac

// Raise an error, returning from the function
#define TAC_RAISE_ERROR( msg )                       do{ errors.Raise( msg, TAC_STACK_FRAME ); return; }      while( false )
#define TAC_RAISE_ERROR_RETURN( msg )                do{ errors.Raise( msg, TAC_STACK_FRAME ); return {}; }   while( false )
#define TAC_RAISE_ERROR_IF( pred, msg)               do{ if( pred ){ TAC_RAISE_ERROR( msg ); } }              while( false )
#define TAC_RAISE_ERROR_IF_RETURN( pred, msg )       do{ if( pred ){ TAC_RAISE_ERROR_RETURN( msg ); } }       while( false )

// Call a function, and upon errors propagates the stack frame.
#define TAC_CALL( call )                             do{ call; if( errors ){ errors.Propagate( TAC_STACK_FRAME ); return;    } } while( false )
#define TAC_CALL_RET( call )                         do{ call; if( errors ){ errors.Propagate( TAC_STACK_FRAME ); return {}; } } while( false )

// Declare a variable from a call that can fail, ie TAC_DECL( const Foo foo{ MakeFoo( errors ) } );
#define TAC_DECL( ... )                              __VA_ARGS__; if( errors ){ errors.Propagate( TAC_STACK_FRAME ); return;    }
#define TAC_DECL_RET( ... )                          __VA_ARGS__; if( errors ){ errors.Propagate( TAC_STACK_FRAME ); return {}; }

