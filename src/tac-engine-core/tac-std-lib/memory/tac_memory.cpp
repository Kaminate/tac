#include "tac_memory.h" // self-inc

#if TAC_SHOULD_IMPORT_STD()
  import std;
#else
  #include <cstdlib>
  #include <cstring>
#endif

namespace Tac
{
  static thread_local StackFrame sNewStackFrame;

  // these should be atomic
  static int memAllocCounter;
  static int memFreeCounter;
  static int memCount;
}

// Generally speaking, there should be no dynmaic allocations per frame
auto Tac::Allocate( const std::size_t sz ) -> void*
{
  void* result{ std::malloc( sz ) };
  
  if constexpr( kIsDebugMode )
  {
    // hmm
    std::memset( result, 0, sz );
  }

  // track dynamic memory allocations
  //if( GameTimer::GetElapsedTime() > 2)
  {
    ++memAllocCounter;
    ++memCount;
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
    ++memFreeCounter;
    --memCount;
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

void  operator delete( void* ptr, const Tac::Happy ) noexcept
{
  Tac::Deallocate( ptr );
}

auto operator new( const std::size_t sz ) -> void*
{
  return Tac::Allocate( sz, Tac::sNewStackFrame );
}

auto operator new( const std::size_t sz, Tac::Happy ) -> void*
{
  return Tac::Allocate( sz, Tac::sNewStackFrame );
}
