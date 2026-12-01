#include "tac_tests.h"

#include "tac-std-lib/containers/tac_fifo_queue.h"
#include "tac-std-lib/containers/tac_forward_list.h"
#include "tac-std-lib/containers/tac_list.h"
#include "tac-std-lib/containers/tac_map.h"
#include "tac-std-lib/containers/tac_set.h"
#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/string/tac_string.h"

void Tac::ListUnitTest()
{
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
    TAC_ASSERT( ( *it ).second == "zero" );
  }

  TAC_ASSERT( myMap.Find( 3 ) == myMap.end() );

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
}

void Tac::FifoQueueUnitTest()
{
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
}
