#include "tac_memory.h" // self-inc

#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/string/tac_short_fixed_string.h"
#include "tac-std-lib/math/tac_math.h" // RoundUpToNearestMultiple

#include <cstdlib>
#include <cstring>
#include <atomic>

namespace Tac
{
  static thread_local StackFrame sNewStackFrame;

  static std::atomic< int > memAllocCounter;
  static std::atomic< int > memFreeCounter;
  static std::atomic< int > memCount;
}

// Generally speaking, there should be no dynmaic allocations per frame
auto Tac::Allocate( const std::size_t sz,
                    dynmc std::size_t alignment,
                    const StackFrame& stackFrame ) -> void*
{
  TAC_UNUSED_PARAMETER( stackFrame );

  // At least what malloc guarantees ( 16 ), so that any memory can be used with SSE
  alignment = Max( alignment, ( std::size_t )__STDCPP_DEFAULT_NEW_ALIGNMENT__ );

  const std::size_t paddedSize{ sz + alignment + sizeof( void* ) - 1 };
  void* block{ std::malloc( paddedSize ) };
  if( !block )
  {
    { static thread_local bool sNoRecurse; if( sNoRecurse ) std::_Exit( -1 ); sNoRecurse = true; }
    TAC_ASSERT_CRITICAL( ShortFixedString::Concat( "Allocate failed: ", ToShortFixedString( sz ), " bytes" ) );
  }

  void* result{ ( void* )RoundUpToNearestMultiple< UPtr >(
    ( UPtr )block + ( UPtr )sizeof( void* ),
    ( UPtr )alignment ) };
  ( ( void** )result )[ -1 ] = block;

  if constexpr( kIsDebugMode )
    std::memset( result, 0xCD, sz );

  // track dynamic memory allocations
  //if( GameTimer::GetElapsedTime() > 2)
  {
    memAllocCounter.fetch_add( 1, std::memory_order_relaxed );
    memCount.fetch_add( 1, std::memory_order_relaxed );
  }
  return result;
}

void Tac::Deallocate( void* ptr )
{
  if( ptr )
  {
    memFreeCounter.fetch_add( 1, std::memory_order_relaxed );
    memCount.fetch_sub( 1, std::memory_order_relaxed );
    std::free( ( ( void** )ptr )[ -1 ] );
  }
}

void Tac::SetNewStackFrame( const StackFrame& stackFrame )   { sNewStackFrame = stackFrame; }
void operator delete( void* ptr ) noexcept                   { Tac::Deallocate( ptr ); }
void operator delete( void* ptr, std::align_val_t ) noexcept { Tac::Deallocate( ptr ); }

auto operator new( const std::size_t sz ) -> void*
{
  return Tac::Allocate( sz, __STDCPP_DEFAULT_NEW_ALIGNMENT__, Tac::sNewStackFrame );
}

auto operator new( const std::size_t sz, const std::align_val_t alignment ) -> void*
{
  return Tac::Allocate( sz, ( std::size_t )alignment, Tac::sNewStackFrame );
}
