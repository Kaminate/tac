// This file is responsible for overloading the global new and delete operators.
// Allocate through TAC_NEW/TAC_DELETE instead of new/delete to route through the memory manager
#pragma once

#if defined( _MSC_VER )
#pragma warning( disable: 28251 ) // inconsistant annotation for new
#endif // #if defined( _MSC_VER )

#include "tac-std-lib/error/tac_stack_frame.h"
#include "tac-std-lib/tac_ints.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h"

#include <memory>
#include <new> // std::align_val_t

//#include <cstddef> // std::size_t

namespace Tac
{
  // Inform the memory manager which line of code is about to allocate memory
  void SetNewStackFrame( const StackFrame& );

  // allocates raw memory (no ctors)
  auto Allocate( std::size_t, std::size_t alignment, const StackFrame& ) -> void*;
  void Deallocate( void* );
}


// Example use: mBytes = TAC_NEW char[ byteCount ];
// Compiler automatically picks which operator new to use
auto operator new ( std::size_t ) -> void*;
auto operator new ( std::size_t, std::align_val_t ) -> void*;

// Each new must be paired with a delete
void operator delete( void* ) noexcept;
void operator delete( void*, std::align_val_t ) noexcept;



#define TAC_NEW ( Tac::SetNewStackFrame( TAC_STACK_FRAME ), false ) ? nullptr : new
#define TAC_PLACEMENT_NEW new
#define TAC_DELETE delete


