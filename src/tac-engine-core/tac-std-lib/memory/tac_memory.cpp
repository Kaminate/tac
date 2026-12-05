#include "tac_memory.h" // self-inc

#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/string/tac_short_fixed_string.h"

#if TAC_SHOULD_IMPORT_STD()
  import std;
#else
  #include <cstdlib>
  #include <cstring>
  #include <atomic>
#endif

namespace Tac
{
  static thread_local StackFrame sNewStackFrame;

  static std::atomic< int > memAllocCounter;
  static std::atomic< int > memFreeCounter;
  static std::atomic< int > memCount;
}

// Generally speaking, there should be no dynmaic allocations per frame
auto Tac::Allocate( const std::size_t sz ) -> void*
{
  void* result{ std::malloc( sz ) };
  if( !result && sz )
  {
    { static thread_local bool sNoRecurse; if( sNoRecurse ) std::_Exit( -1 ); sNoRecurse = true; }
    TAC_ASSERT_CRITICAL( ShortFixedString::Concat( "Allocate failed: ", ToShortFixedString( sz ), " bytes" ) );
  }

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

auto Tac::Allocate( const std::size_t sz, const StackFrame stackFrame ) -> void*
{
  TAC_UNUSED_PARAMETER( stackFrame );
  return Tac::Allocate( sz );
}

void  Tac::Deallocate( void* ptr )
{
  if( ptr )
  {
    memFreeCounter.fetch_add( 1, std::memory_order_relaxed );
    memCount.fetch_sub( 1, std::memory_order_relaxed );
    std::free( ptr );
  }
}

void  Tac::SetNewStackFrame( const StackFrame& stackFrame )
{
  sNewStackFrame = stackFrame;
}

void  operator delete( void* ptr ) noexcept
{
  Tac::Deallocate( ptr );
}

void  operator delete( void* ptr, const std::size_t ) noexcept
{
  Tac::Deallocate( ptr );
}

auto operator new( const std::size_t sz ) -> void*
{
  return Tac::Allocate( sz, Tac::sNewStackFrame );
}
