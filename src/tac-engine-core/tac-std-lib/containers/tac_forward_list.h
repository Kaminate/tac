#pragma once

#include "tac-std-lib/memory/tac_memory.h"
#include "tac-std-lib/error/tac_assert.h"

namespace Tac
{
  template< typename T > struct ForwardList;
}


// To whoever may be reading this:
//
//    Why are you using a list when you could be using a better data structure?
template< typename T >
struct Tac::ForwardList
{
private:
  struct Node
  {
    T        mT    {};
    Node*    mNext {};
  };

public:
  struct ConstIterator
  {
    explicit operator bool()       { return mNode; }
    auto operator *() -> const T&  { return mNode->mT; }
    void operator ++()             { mNode = mNode->mNext; }
    bool operator == ( const ConstIterator& ) const = default;

    const Node* mNode {};
  };

  struct Iterator
  {
    explicit operator bool() { return mNode; }
    auto operator *() -> T&  { return mNode->mT; }
    void operator ++()       { mNode = mNode->mNext; }
    bool operator == ( const Iterator& ) const = default;

    Node* mNode {};
  };

  ~ForwardList()                           { Clear(); }
  ForwardList() = default;
  ForwardList( const ForwardList& l )      { assign( l ); }
  void PushFront( T );
  auto PopFront() -> T;
  auto begin() -> Iterator                 { return { mHead }; }
  auto end() -> Iterator                   { return {}; }
  auto begin() const -> ConstIterator      { return { mHead }; }
  auto end() const -> ConstIterator        { return {}; }
  bool empty() const                       { return !mSize; }
  auto size() const -> int                 { return mSize; }
  void Clear();
  void operator = ( const ForwardList& l ) { assign( l ); }

private:

  void assign( const ForwardList& );

  Node* mHead {};
  int   mSize {};
};

template< typename T >
void Tac::ForwardList<T>::Clear()
{
  while( mHead )
  {
    Node* next{ mHead->mNext };
    TAC_DELETE mHead;
    mHead = next;
  }

  mSize = 0;
}

template< typename T >
void Tac::ForwardList<T>::assign( const ForwardList& other )
{
  ForwardList tmp;
  for( const T& t : other )
    tmp.PushFront( t );
  Clear();
  for( const T& t : tmp )
    PushFront( t );
}

template< typename T >
void Tac::ForwardList<T>::PushFront( T t )
{
  mHead = TAC_NEW Node{ .mT = t, .mNext = mHead };
  mSize++;
}

template< typename T >
auto Tac::ForwardList<T>::PopFront() -> T
{
  TAC_ASSERT( mHead );
  Node* oldHead{ mHead };
  T t{ oldHead->mT };
  mHead = oldHead->mNext;
  TAC_DELETE oldHead;
  mSize--;
  return t;
}

