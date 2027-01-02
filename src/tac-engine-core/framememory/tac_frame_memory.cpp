#include "tac_frame_memory.h" // self-inc

#include "tac-std-lib/algorithm/tac_algorithm.h" // Max
#include "tac-std-lib/math/tac_math.h" // RoundUpToNearestMultiple
#include "tac-std-lib/memory/tac_memory.h"
//#include "tac-std-lib/containers/tac_array.h"
#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/string/tac_string_view.h"
#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/tac_ints.h" // UPtr

namespace Tac
{
  // -----------------------------------------------------------------------------------------------

  struct ThreadAllocator
  {
    void Init( int byteCount );
    auto Allocate( int byteCount, int alignment ) -> void*;
    bool IsAllocated( const void* );
    int   mCapacity {};
    int   mIndex    {}; // reset each frame
    int   mPeak     {};
    char* mBytes    {};
  };

  void ThreadAllocator::Init( int byteCount )
  {
    mBytes = TAC_NEW char[ byteCount ];
    mCapacity = byteCount;
  }

  auto ThreadAllocator::Allocate( int byteCount, int alignment ) -> void*
  {
    // Align the address instead of mIndex, because mBytes may be less aligned than requested
    const UPtr unaligned { ( UPtr )( mBytes + mIndex ) };
    const UPtr aligned { RoundUpToNearestMultiple( unaligned, ( UPtr )alignment ) };
    const int begin { mIndex + ( int )( aligned - unaligned ) };
    TAC_ASSERT_MSG( begin + byteCount <= mCapacity, "Out of frame memory" );
    mIndex = begin + byteCount;
    mPeak = Max( mPeak, mIndex );
    return mBytes + begin;
  }

  bool ThreadAllocator::IsAllocated( const void* ptr )
  {
    return ptr >= mBytes && ptr < mBytes + mCapacity;
  }

  // -----------------------------------------------------------------------------------------------

  static thread_local ThreadAllocator sFrameAllocator;

  // -----------------------------------------------------------------------------------------------
}

auto Tac::FrameMemoryAllocate( int byteCount, int alignment ) -> void*
{
  return sFrameAllocator.Allocate( byteCount, alignment );
}

void Tac::FrameMemoryInitThreadAllocator( int byteCount )
{
  TAC_ASSERT( byteCount && !sFrameAllocator.mBytes );
  sFrameAllocator.Init( byteCount );
}

void Tac::FrameMemoryBeginFrame()              { sFrameAllocator.mIndex = 0; }

auto Tac::FrameMemoryGetPeakByteCount() -> int { return sFrameAllocator.mPeak; }

auto Tac::FrameMemoryGetCapacity() -> int      { return sFrameAllocator.mCapacity; }

auto Tac::FrameMemoryCopy( const void* src, int n ) -> StringView
{
  auto dst { ( char* )FrameMemoryAllocate( n ) };
  MemCpy( dst, src, n );
  return { dst, n };
}

auto Tac::FrameMemoryCopy( const StringView s) -> StringView
{
  const char* src { s.data() };
  const int n { s.size() };
  auto dst { ( char* )FrameMemoryAllocate( n + 1 ) };
  MemCpy( dst, src, n );
  dst[ n ] = '\0';
  return { dst, n };
}

bool Tac::FrameMemoryIsAllocated( const void* ptr )
{
  return sFrameAllocator.IsAllocated( ptr );
}

