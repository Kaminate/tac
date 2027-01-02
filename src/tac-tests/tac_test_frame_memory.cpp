#include "tac_tests.h"

#include "tac-engine-core/framememory/tac_frame_memory.h"
#include "tac-engine-core/framememory/tac_frame_vector.h"
#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/memory/tac_memory.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h"
#include "tac-std-lib/string/tac_string_view.h"
#include "tac-std-lib/tac_ints.h"

namespace Tac
{
  static constexpr int kFrameMemoryByteCount{ 4096 };

  // Counts assignments to / moves from memory that never had a constructor run on it
  struct FrameElement
  {
    static constexpr int kAlive{ 0x600DF00D };

    FrameElement() = default;
    FrameElement( int val ) : mVal{ val }       {}
    FrameElement( const FrameElement& other )   { Read( other ); }
    FrameElement( FrameElement&& other )        { Read( other ); other.mVal = -1; }
    void operator =( const FrameElement& other ) { CheckAlive(); Read( other ); }
    void operator =( FrameElement&& other )      { CheckAlive(); Read( other ); other.mVal = -1; }

    void CheckAlive() const                     { sErrorCount += mAlive != kAlive; }
    void Read( const FrameElement& other )      { other.CheckAlive(); mVal = other.mVal; }

    static inline int sErrorCount{};

    int mAlive { kAlive };
    int mVal   { 7 };
  };

  // Needs more alignment than the frame memory itself has
  struct alignas( 256 ) Aligned256 { int mVals[ 64 ]{}; };

  static bool IsAligned16( const void* p ) { return !( ( UPtr )p % 16 ); }

  // Fill frame memory with garbage, so that the tests can't pass by luck
  static void DirtyFrameMemory()
  {
    FrameMemoryBeginFrame();
    auto bytes{ ( char* )FrameMemoryAllocate( kFrameMemoryByteCount ) };
    for( int i{}; i < kFrameMemoryByteCount; ++i )
      bytes[ i ] = 'z';
    FrameMemoryBeginFrame();
  }

  static void TestFrameMemoryAlignment()
  {
    FrameMemoryBeginFrame();
    for( int i{}; i < 80; ++i )
    {
      const StringView str{ FrameMemoryCopy( StringView( "abcd" ) ) };
      TAC_ASSERT( str == StringView( "abcd" ) );
      TAC_ASSERT( IsAligned16( str.data() ) );

      const int byteCount{ 1 + i % 40 };
      auto bytes{ ( const char* )FrameMemoryAllocate( byteCount ) };
      TAC_ASSERT( IsAligned16( bytes ) );
      TAC_ASSERT( FrameMemoryIsAllocated( bytes ) );
      TAC_ASSERT( FrameMemoryIsAllocated( bytes + byteCount - 1 ) );
    }
  }

  static void TestFrameMemoryVectorAlignment()
  {
    // The odd sized allocations in between mean that they can't all be aligned by luck
    FrameMemoryBeginFrame();
    for( int i{}; i < 4; ++i )
    {
      FrameMemoryAllocate( 1 + i * 2, 1 );
      FrameMemoryVector< Aligned256 > v( 1 );
      TAC_ASSERT( !( ( UPtr )v.data() % alignof( Aligned256 ) ) );
    }

    // Only pads as much as the type needs
    const auto a{ ( const char* )FrameMemoryAllocate( 1, 1 ) };
    TAC_ASSERT( FrameMemoryAllocate( 1, 1 ) == a + 1 );
  }

  static void TestFrameMemoryBeginFrame()
  {
    FrameMemoryBeginFrame();
    const void* first{ FrameMemoryAllocate( 5 ) };
    TAC_ASSERT( FrameMemoryAllocate( 5 ) == ( const char* )first + 16 );

    // Each frame starts over, and can use all of the memory
    FrameMemoryBeginFrame();
    TAC_ASSERT( FrameMemoryAllocate( kFrameMemoryByteCount ) == first );
    TAC_ASSERT( FrameMemoryGetCapacity() == kFrameMemoryByteCount );
    TAC_ASSERT( FrameMemoryGetPeakByteCount() == kFrameMemoryByteCount );

    // The peak is of all frames, not just the current one
    FrameMemoryBeginFrame();
    TAC_ASSERT( FrameMemoryAllocate( 5 ) == first );
    TAC_ASSERT( FrameMemoryGetPeakByteCount() == kFrameMemoryByteCount );
  }

  static void TestFrameMemoryVector()
  {
    DirtyFrameMemory();

    // Growing keeps the elements
    FrameMemoryVector< FrameElement > v;
    for( int i{}; i < 20; ++i )
      v.push_back( FrameElement( i ) );
    TAC_ASSERT( v.size() == 20 );
    for( int i{}; i < 20; ++i )
      TAC_ASSERT( v[ i ].mVal == i );

    // resize constructs the new elements, and keeps the old ones
    v.resize( 30 );
    TAC_ASSERT( v.size() == 30 );
    for( int i{}; i < 30; ++i )
      TAC_ASSERT( v[ i ].mVal == ( i < 20 ? i : 7 ) );

    // push_back of our own element, while growing
    FrameMemoryVector< FrameElement > self{ FrameElement( 5 ) };
    TAC_ASSERT( self.mTCount == self.mTCapacity );
    self.push_back( self[ 0 ] );
    TAC_ASSERT( self.size() == 2 && self[ 0 ].mVal == 5 && self[ 1 ].mVal == 5 );

    FrameMemoryVector< FrameElement > filled( 3, FrameElement( 9 ) );
    TAC_ASSERT( filled.size() == 3 && filled[ 0 ].mVal == 9 && filled[ 2 ].mVal == 9 );

    FrameMemoryVector< FrameElement > copied( filled.begin(), filled.end() );
    TAC_ASSERT( copied.size() == 3 && copied[ 0 ].mVal == 9 && copied[ 2 ].mVal == 9 );

    TAC_ASSERT( !FrameElement::sErrorCount );

    // Built in types are zeroed
    FrameMemoryVector< int > ints( 10 );
    for( int i : ints )
      TAC_ASSERT( !i );
  }
}

void Tac::FrameMemoryUnitTest()
{
  FrameMemoryInitThreadAllocator( kFrameMemoryByteCount );
  TestFrameMemoryAlignment();
  TestFrameMemoryVectorAlignment();
  TestFrameMemoryBeginFrame();
  TestFrameMemoryVector();
}
