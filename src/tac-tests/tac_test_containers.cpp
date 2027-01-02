#include "tac_tests.h"

#include "tac-std-lib/algorithm/tac_algorithm.h"
#include "tac-std-lib/containers/tac_fifo_queue.h"
#include "tac-std-lib/containers/tac_forward_list.h"
#include "tac-std-lib/containers/tac_list.h"
#include "tac-std-lib/containers/tac_map.h"
#include "tac-std-lib/containers/tac_set.h"
#include "tac-std-lib/containers/tac_vector.h"
#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/memory/tac_memory.h"
#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/tac_ints.h"

namespace Tac
{
  // Needs more alignment than malloc gives
  struct alignas( 64 ) Aligned64
  {
    static bool IsAligned( const void* p ) { return !( ( UPtr )p % 64 ); }

    int mVals[ 16 ]{};
  };

  // Hashes to one of the last 4 or first 4 slots, whatever the capacity.
  // This makes lots of collisions, and probing that wraps around the end of the array.
  struct WrapKey
  {
    bool operator ==( const WrapKey& ) const = default;

    int mVal{};
  };

  static auto Hash( WrapKey key ) -> HashValue { return ( HashValue )( key.mVal % 8 - 4 ); }

  // Deterministic, so that failures reproduce
  struct FuzzRandom
  {
    auto Next( int n ) -> int
    {
      mState = mState * 1664525 + 1013904223;
      return ( int )( ( mState >> 16 ) % ( u32 )n ); // the low bits aren't very random
    }

    u32 mState{ 1 };
  };
}

void Tac::MemoryUnitTest()
{
  // Keep them all alive at once, so that they can't all be aligned by luck
  const int n{ 20 };
  Aligned64* arrays[ n ]{};
  Aligned64* singles[ n ]{};
  for( int i{}; i < n; ++i )
  {
    arrays[ i ] = TAC_NEW Aligned64[ 3 ];
    singles[ i ] = TAC_NEW Aligned64;
    TAC_ASSERT( Aligned64::IsAligned( arrays[ i ] ) );
    TAC_ASSERT( Aligned64::IsAligned( singles[ i ] ) );
  }

  for( int i{}; i < n; ++i )
  {
    TAC_DELETE[] arrays[ i ];
    TAC_DELETE singles[ i ];
  }

  // Everything is aligned to at least 16, like malloc, even if the type needs less
  Vector< char > vectors[ n ];
  for( Vector< char >& v : vectors )
  {
    v.resize( 1 );
    TAC_ASSERT( !( ( UPtr )v.data() % 16 ) );
  }
}

void Tac::ListUnitTest()
{
  // Checks size, and that the list holds [first, first + n) walking both forwards and backwards.
  // Walking backwards catches a sentinel that wasn't relinked after a move.
  const auto holdsRange { []( List< int >& list, const int first, const int n ) -> bool
  {
    if( list.size() != n )
      return false;

    int expected { first };
    for( const int i : list )
      if( i != expected++ )
        return false;

    expected = first + n - 1;
    for( auto it { list.rbegin() }; it != list.end(); --it )
      if( *it != expected-- )
        return false;

    return expected == first - 1;
  } };

  List< String > myStrs;
  myStrs.push_back( "hello" );
  {
    List< String > myStrsCopyCtor( myStrs );
  }
  {
    List< String > myStrsAssignOp;
    myStrsAssignOp = myStrs;
  }

  List< int > myList;
  myList.push_front( 3 );
  myList.push_front( 2 );
  myList.push_front( 1 );
  myList.push_back( 100 );
  myList.push_back( 4 );
  myList.push_back( 5 );
  myList.push_back( 6 );



  if( auto it = myList.Find( 100 ) )
    myList.erase( it );

  {
    int expected { 1 };
    for( const int i : myList )
      TAC_ASSERT( i == expected++ );
    TAC_ASSERT( expected == 7 );
  }

  for( int expected { 1 }; !myList.empty(); ++expected )
  {
    const int val{ myList.pop_front() };
    TAC_ASSERT( val == expected );
  }

  // move ctor
  {
    List< int > a;
    a.push_back( 1 );
    a.push_back( 2 );
    a.push_back( 3 );
    List< int > b( move( a ) );
    TAC_ASSERT( holdsRange( b, 1, 3 ) );
    TAC_ASSERT( holdsRange( a, 0, 0 ) );

    // the moved-from list is still usable
    a.push_back( 7 );
    TAC_ASSERT( holdsRange( a, 7, 1 ) );
  }

  // move assign over a non-empty list
  {
    List< int > a;
    a.push_back( 1 );
    a.push_back( 2 );
    List< int > b;
    b.push_back( 9 );
    b = move( a );
    TAC_ASSERT( holdsRange( b, 1, 2 ) );
    TAC_ASSERT( holdsRange( a, 9, 1 ) ); // move assign swaps, a frees b's old nodes later
  }

  // move an empty list
  {
    List< int > a;
    List< int > b( move( a ) );
    TAC_ASSERT( holdsRange( b, 0, 0 ) );
    b.push_back( 4 );
    TAC_ASSERT( holdsRange( b, 4, 1 ) );
  }

  // self move assign is a no-op
  {
    List< int > a;
    a.push_back( 1 );
    List< int >& alias { a };
    a = move( alias );
    TAC_ASSERT( holdsRange( a, 1, 1 ) );
  }

  // self copy assign keeps the contents
  {
    List< int > a;
    a.push_back( 1 );
    a.push_back( 2 );
    const List< int >& alias { a };
    a = alias;
    TAC_ASSERT( holdsRange( a, 1, 2 ) );
  }

  // pop_back
  {
    List< int > a;
    a.push_back( 1 );
    a.push_back( 2 );
    a.push_back( 3 );
    TAC_ASSERT( a.pop_back() == 3 );
    TAC_ASSERT( holdsRange( a, 1, 2 ) );
  }

  // member swap, both non-empty
  {
    List< int > a;
    a.push_back( 1 );
    List< int > b;
    b.push_back( 5 );
    b.push_back( 6 );
    a.swap( b );
    TAC_ASSERT( holdsRange( a, 5, 2 ) );
    TAC_ASSERT( holdsRange( b, 1, 1 ) );
  }

  // member swap, one empty
  {
    List< int > a;
    List< int > b;
    b.push_back( 5 );
    a.swap( b );
    TAC_ASSERT( holdsRange( a, 5, 1 ) );
    TAC_ASSERT( holdsRange( b, 0, 0 ) );
    b.push_back( 8 );
    TAC_ASSERT( holdsRange( b, 8, 1 ) );
  }

  // Swap goes through the move ctor and move assign
  {
    List< int > a;
    a.push_back( 1 );
    a.push_back( 2 );
    List< int > b;
    b.push_back( 5 );
    b.push_back( 6 );
    b.push_back( 7 );
    Swap( a, b );
    TAC_ASSERT( holdsRange( a, 5, 3 ) );
    TAC_ASSERT( holdsRange( b, 1, 2 ) );
  }
}

void Tac::ForwardListUnitTest()
{
  ForwardList< int > myList;
  myList.PushFront( 3 );
  myList.PushFront( 2 );
  myList.PushFront( 1 );


  ForwardList< String > myStrs;
  myStrs.PushFront( "hello" );
  myStrs.PushFront( "world" );

  // test double delete on operator =
  {
    ForwardList< String > myStrs2;
    myStrs2 = myStrs;
  }

  // test double delete on copy ctor
  {
    ForwardList< String > myStrs3(myStrs);
    ( void )myStrs3;
  }

  {
    int expected { 1 };
    for( const int i : myList )
      TAC_ASSERT( i == expected++ );
    TAC_ASSERT( expected == 4 );
  }

  for( int expected { 1 }; !myList.empty(); ++expected )
  {
    const int val { myList.PopFront() };
    TAC_ASSERT( val == expected );
  }
}

void Tac::MapUnitTest()
{
  Map< int, String > myMap;

  myMap[ 0 ] = "zero";
  myMap[ 1 ] = "one";
  myMap[ 2 ] = "two";

  {
    Map< int, String > mapA;
    mapA.insert_or_assign( 1, "hi" );

    // Check for double delete on copy constructor
    {
      Map< int, String > mapB( mapA );
    }

    // Check for double delete on operator =
    {
      Map< int, String > mapC;
      mapC = mapA;
    }

    // Moving takes the entries without copying them
    {
      const String* val { &mapA[ 1 ] };
      Map< int, String > mapD( move( mapA ) );
      TAC_ASSERT( mapA.empty() );
      TAC_ASSERT( &mapD[ 1 ] == val );

      Map< int, String > mapE;
      mapE[ 2 ] = "bye";
      mapE = move( mapD );
      TAC_ASSERT( mapD.empty() );
      TAC_ASSERT( mapE.size() == 1 );
      TAC_ASSERT( &mapE[ 1 ] == val );

      // A moved-from map can be used again
      mapD[ 3 ] = "again";
      TAC_ASSERT( mapD.size() == 1 );
    }
  }

  {
    int count {};
    for( const auto& [first, second] : myMap )
    {
      TAC_ASSERT( myMap[ first ] == second );
      ++count;
    }
    TAC_ASSERT( count == 3 );
  }

  {
    auto it { myMap.Find( 0 ) };
    TAC_ASSERT( it != myMap.end() );
    auto& [_, val] { *it };
    TAC_ASSERT( val == "zero" );
  }

  TAC_ASSERT( myMap.Find( 3 ) == myMap.end() );

  // Copies have the same entries, and are independent of the original
  {
    Map< int, String > original;
    for( int i{}; i < 20; ++i ) // enough to grow
      original[ i ] = i % 2 ? "odd" : "even";

    Map< int, String > constructed( original );
    Map< int, String > assigned;
    assigned[ 100 ] = "replaced by the assignment";
    assigned = original;

    for( Map< int, String >* copy : { &constructed, &assigned } )
    {
      TAC_ASSERT( copy->size() == 20 );
      TAC_ASSERT( !copy->contains( 100 ) );
      for( int i{}; i < 20; ++i )
      {
        const auto it{ copy->Find( i ) };
        TAC_ASSERT( it );
        TAC_ASSERT( it->second == ( i % 2 ? "odd" : "even" ) );
      }

      ( *copy )[ 0 ] = "changed";
      copy->erase( 1 );
      TAC_ASSERT( original.size() == 20 );
      TAC_ASSERT( original[ 0 ] == "even" );
      TAC_ASSERT( original.contains( 1 ) );
    }

    const Map< int, String >& self{ original };
    original = self;
    TAC_ASSERT( original.size() == 20 );
    TAC_ASSERT( original[ 19 ] == "odd" );

    original = Map< int, String >{};
    TAC_ASSERT( original.empty() );
    TAC_ASSERT( constructed.size() == 19 );
  }

  // Randomly assign and erase, comparing against an array (0 means absent).
  // More keys means more growth.
  FuzzRandom random;
  for( const int nKeys : { 4, 16, 64 } )
  {
    Map< WrapKey, int > map;
    int expected[ 64 ]{};
    for( int step{ 1 }; step <= 2000; ++step )
    {
      const int iKey{ random.Next( nKeys ) };
      if( random.Next( 2 ) )
      {
        map.insert_or_assign( WrapKey{ iKey }, step );
        expected[ iKey ] = step;
      }
      else
      {
        map.erase( WrapKey{ iKey } );
        expected[ iKey ] = 0;
      }

      int size{};
      for( int i{}; i < nKeys; ++i )
      {
        const auto it{ map.Find( WrapKey{ i } ) };
        TAC_ASSERT( ( it ? it->second : 0 ) == expected[ i ] );
        size += expected[ i ] ? 1 : 0;
      }
      TAC_ASSERT( map.size() == size );

      int count{};
      for( const auto& [ key, val ] : map )
      {
        TAC_ASSERT( expected[ key.mVal ] == val );
        ++count;
      }
      TAC_ASSERT( count == size );
    }
  }
}

void Tac::SetUnitTest()
{
  Set< int > mySet;
  mySet.insert( 1 );
  mySet.insert( 2 );
  mySet.insert( 3 );
  TAC_ASSERT( true == mySet.Contains( 2 ) );
  TAC_ASSERT( false == mySet.Contains( 4 ) );
  int count {};
  for( const int i : mySet )
  {
    TAC_ASSERT( mySet.Contains( i ) );
    ++count;
  }
  TAC_ASSERT( count == 3 );

  // Copies have the same elements, and are independent of the original
  {
    Set< int > original;
    for( int i{}; i < 20; ++i ) // enough to grow
      original.insert( i );

    Set< int > constructed( original );
    Set< int > assigned;
    assigned.insert( 100 );
    assigned = original;

    for( Set< int >* copy : { &constructed, &assigned } )
    {
      TAC_ASSERT( copy->size() == 20 );
      TAC_ASSERT( !copy->contains( 100 ) );
      for( int i{}; i < 20; ++i )
      {
        TAC_ASSERT( copy->contains( i ) );
      }

      copy->erase( 1 );
      copy->insert( 200 );
      TAC_ASSERT( original.size() == 20 );
      TAC_ASSERT( original.contains( 1 ) );
      TAC_ASSERT( !original.contains( 200 ) );
    }

    const Set< int >& self{ original };
    original = self;
    TAC_ASSERT( original.size() == 20 );
    TAC_ASSERT( original.contains( 19 ) );
  }

  // Randomly insert and erase, comparing against an array. More keys means more growth.
  FuzzRandom random;
  for( const int nKeys : { 4, 16, 64 } )
  {
    Set< WrapKey > set;
    bool expected[ 64 ]{};
    for( int step{}; step < 2000; ++step )
    {
      const int iKey{ random.Next( nKeys ) };
      if( random.Next( 2 ) )
      {
        const bool inserted{ set.insert( WrapKey{ iKey } ) };
        TAC_ASSERT( inserted == !expected[ iKey ] );
        expected[ iKey ] = true;
      }
      else
      {
        set.erase( WrapKey{ iKey } );
        expected[ iKey ] = false;
      }

      int size{};
      for( int i{}; i < nKeys; ++i )
      {
        TAC_ASSERT( set.contains( WrapKey{ i } ) == expected[ i ] );
        size += expected[ i ] ? 1 : 0;
      }
      TAC_ASSERT( set.size() == size );

      int iterated{};
      for( const WrapKey& key : set )
      {
        TAC_ASSERT( expected[ key.mVal ] );
        ++iterated;
      }
      TAC_ASSERT( iterated == size );
    }
  }
}

void Tac::FifoQueueUnitTest()
{
  // Elements that need more alignment than malloc gives
  {
    FifoQueue< Aligned64 > queues[ 20 ];
    for( FifoQueue< Aligned64 >& queue : queues )
    {
      for( int i{}; i < 10; ++i )
      {
        queue.push( Aligned64{ .mVals{ i } } );
        TAC_ASSERT( Aligned64::IsAligned( queue.data() ) );
      }

      for( int i{}; i < 10; ++i, queue.pop() )
        TAC_ASSERT( queue.front().mVals[ 0 ] == i );
    }
  }

  // Push 3 elements, pop 3 elements
  {
    FifoQueue< int > myQueue;
    myQueue.push( 1 );
    myQueue.push( 2 );
    myQueue.push( 3 );
    TAC_ASSERT( myQueue.front() == 1 );
    TAC_ASSERT( myQueue.back() == 3 );
    myQueue.pop();
    TAC_ASSERT( myQueue.front() == 2 );
    TAC_ASSERT( myQueue.back() == 3 );
    myQueue.pop();
    TAC_ASSERT( myQueue.front() == 3 );
    TAC_ASSERT( myQueue.back() == 3 );
    myQueue.pop();
    TAC_ASSERT( myQueue.empty() );
  }

  // Push 4 elements, pop 2 elements, push 2 element, pop 4 elements
  // (should cause queue to wrap around)
  {
    FifoQueue< int > myQueue;
    myQueue.push( 1 );
    myQueue.push( 2 );
    myQueue.push( 3 );
    myQueue.push( 4 );
    myQueue.pop();
    TAC_ASSERT( myQueue.front() == 2 );
    TAC_ASSERT( myQueue.back() == 4 );
    myQueue.pop();
    TAC_ASSERT( myQueue.front() == 3 );
    TAC_ASSERT( myQueue.back() == 4 );
    myQueue.push( 5 );
    TAC_ASSERT( myQueue.front() == 3 );
    TAC_ASSERT( myQueue.back() == 5 );
    myQueue.push( 6 );

    // Test iterator ability to wrap around
    int i{};
    for( int j : myQueue )
    {
      TAC_ASSERT( i != 0 || j == 3 );
      TAC_ASSERT( i != 1 || j == 4 );
      TAC_ASSERT( i != 2 || j == 5 );
      TAC_ASSERT( i != 3 || j == 6 );
      i++;
    }
    TAC_ASSERT( myQueue.front() == 3 );
    TAC_ASSERT( myQueue.back() == 6 );
    myQueue.pop();
    TAC_ASSERT( myQueue.front() == 4 );
    TAC_ASSERT( myQueue.back() == 6 );
    myQueue.pop();
    TAC_ASSERT( myQueue.front() == 5 );
    TAC_ASSERT( myQueue.back() == 6 );
    myQueue.pop();
    TAC_ASSERT( myQueue.front() == 6 );
    TAC_ASSERT( myQueue.back() == 6 );
    myQueue.pop();
    TAC_ASSERT( myQueue.empty() );
  }

  // Copy and compare
  {
    // Wraps around, so equal queues can have different memory layouts
    FifoQueue< String > a;
    for( const char* s : { "x", "y", "1", "2" } )
      a.push( s );
    a.pop();
    a.pop();
    a.push( "3" );
    a.push( "4" );

    FifoQueue< String > b( a );
    TAC_ASSERT( b.size() == 4 );
    TAC_ASSERT( b.front() == "1" );
    TAC_ASSERT( b.back() == "4" );
    TAC_ASSERT( a == b );

    // The copy is independent
    b.back() = "5";
    TAC_ASSERT( a != b );
    TAC_ASSERT( a.back() == "4" );

    b.pop();
    TAC_ASSERT( a != b );

    b = a;
    TAC_ASSERT( a == b );

    const FifoQueue< String >& self{ a };
    a = self;
    TAC_ASSERT( a == b );

    TAC_ASSERT( FifoQueue< String >() == FifoQueue< String >() );
  }
}

namespace
{
  // No default constructor, and the const member blocks copy assignment
  struct Handle
  {
    explicit Handle( int id ) : mId{ id } { sAlive++; }
    Handle( const Handle& h ) : mId{ h.mId } { sAlive++; }
    ~Handle() { sAlive--; }
    const int mId;
    static inline int sAlive;
  };
}

void Tac::VectorUnitTest()
{
  // resize( size() + 1 ) grows geometrically: the gap between reallocations keeps growing.
  // Exact growth would realloc every time (gap 1), and fixed-step growth would have a constant gap.
  // The growth factor itself isn't tested.
  {
    Vector< int > v;
    const int* prevData{};
    int        firstGap{};
    int        prevGap{};
    int        gap{};
    for( int i{}; i < 1000; ++i )
    {
      v.resize( v.size() + 1 );
      v[ i ] = i;
      gap++;
      if( v.data() == prevData )
        continue;

      // Reallocated (the new buffer is allocated before the old one is freed, so the pointer changes)
      if( prevData )
      {
        TAC_ASSERT( gap >= prevGap );
        firstGap = firstGap ? firstGap : gap;
        prevGap = gap;
      }

      prevData = v.data();
      gap = 0;
    }

    TAC_ASSERT( prevGap > firstGap );
    for( int i{}; i < 1000; ++i )
      TAC_ASSERT( v[ i ] == i );
  }

  // Shrinking keeps the elements in front
  {
    Vector< int > v;
    v.resize( 10, 7 );
    v.resize( 3 );
    TAC_ASSERT( v.size() == 3 );
    TAC_ASSERT( v[ 0 ] == 7 && v[ 2 ] == 7 );
  }

  // Erase removes every match, and keeps the order of the rest
  {
    Vector< int > v;
    for( int i : { 1, 2, 3, 2, 4 } )
      v.push_back( i );

    TAC_ASSERT( Erase( v, v[ 1 ] ) == 2 ); // The value is one of its own elements
    TAC_ASSERT( v.size() == 3 && v[ 0 ] == 1 && v[ 1 ] == 3 && v[ 2 ] == 4 );
    TAC_ASSERT( Erase( v, 5 ) == 0 && v.size() == 3 );
  }

  // Copying only needs a copy constructor: no default constructor, no copy assignment
  {
    {
      Vector< Handle > a;
      for( int i{}; i < 5; ++i )
        a.push_back( Handle( i ) );

      Vector< Handle > b{ a };
      TAC_ASSERT( b.size() == 5 && b[ 4 ].mId == 4 );

      b = a;
      b = b;
      TAC_ASSERT( b.size() == 5 && b[ 4 ].mId == 4 );

      // Assign from a range inside itself
      b.assign( b.data() + 1, b.data() + 3 );
      TAC_ASSERT( b.size() == 2 && b[ 0 ].mId == 1 && b[ 1 ].mId == 2 );

      // Fill with one of its own elements, growing past the capacity
      b.assign( 100, b[ 1 ] );
      TAC_ASSERT( b.size() == 100 && b[ 0 ].mId == 2 && b[ 99 ].mId == 2 );

      b.resize( 200, b[ 0 ] );
      TAC_ASSERT( b.size() == 200 && b[ 199 ].mId == 2 );

      const Vector< Handle > c( 3, Handle( 9 ) );
      TAC_ASSERT( c.size() == 3 && c[ 2 ].mId == 9 );

      // ShrinkToFit keeps the elements and drops the spare capacity
      b.resize( 10, Handle( 0 ) );
      b.ShrinkToFit();
      TAC_ASSERT( b.size() == 10 && b.mTCapacity == 10 && b[ 9 ].mId == 2 );

      // ShrinkToFit on an empty vector frees the buffer
      b.clear();
      b.ShrinkToFit();
      TAC_ASSERT( !b.mTs && !b.mTCapacity );
    }

    TAC_ASSERT( Handle::sAlive == 0 );
  }

  // Elements that need more alignment than malloc gives
  {
    Vector< Vector< Aligned64 > > vectors( 20 );
    for( Vector< Aligned64 >& v : vectors )
    {
      for( int i{}; i < 10; ++i )
      {
        v.push_back( Aligned64{ .mVals{ i } } );
        TAC_ASSERT( Aligned64::IsAligned( v.data() ) );
      }

      for( int i{}; i < 10; ++i )
        TAC_ASSERT( v[ i ].mVals[ 0 ] == i );
    }
  }
}
