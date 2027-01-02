#pragma once

#include "tac-std-lib/algorithm/tac_algorithm.h" // Swap
#include "tac-std-lib/dataprocess/tac_hash.h"
#include "tac-std-lib/memory/tac_memory.h"
#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h"

#define TAC_SET_STL() 1

#if TAC_SET_STL()

#include <set>

namespace Tac
{
  template< typename T >
  struct Set : public std::set< T >
  {
    using ConstIterator = std::set< T >::const_iterator;

    bool Contains( const T& t ) const { return this->contains( t ); }
  };
}
#else

// hash map, collisions are cache-coherent via linear probing

namespace Tac
{
  template< typename T >
  struct Set;
}

template< typename T >
struct Tac::Set
{
  struct Node
  {
    HashValue mHash     {};
    T         mT        {};
    bool      mOccupied {};
  };

  struct ConstIterator
  {
    bool        operator ==( const ConstIterator& ) const = default;
    void        operator ++();
    auto operator *() const -> const T& { return mCur->mT; }

    const Node* mCur       {};
    int         mRemaining {};
  };

  struct Iterator
  {
    bool     operator ==( const Iterator& ) const = default;
    void     operator ++();
    auto operator *() const -> T& { return mCur->mT; }

    Node*    mCur       {};
    int      mRemaining {};
  };

  Set() = default;
  ~Set()                                { TAC_DELETE[] mNodes; }

  Set( Set&& other ) : Set()            { swap( other ); }
  Set( const Set& other ) : Set()       { assign( other ); }

  void operator = ( Set&& other )       { Set tmp( Tac::move( other ) ); swap( tmp ); }
  void operator = ( const Set& other )  { assign( other ); }

  auto begin() -> Iterator;
  auto end() -> Iterator                { return {}; }
  auto begin() const -> ConstIterator;
  auto end() const -> ConstIterator     { return {}; }
  void Remove( const T& );
  void erase( const T& t )              { Remove( t ); }
  bool Contains( const T& t ) const     { return FindNode( t ); }
  bool contains( const T& t ) const     { return Contains( t ); }
  void clear();
  auto size() const -> int              { return mSize; }
  bool empty() const                    { return !mSize; }
  bool insert( const T& );
  void Reserve( int );

private:
  auto FindNode( const T& ) -> Node*; // null if not found
  auto FindNode( const T& ) const -> const Node*;
  auto FindNodeIndex( const T&, HashValue ) const -> int;
  auto FindEmptyIndex( HashValue ) const -> int;
  auto BaseIndex( HashValue hash ) const -> int  { return ( int )( hash & ( HashValue )( mCapacity - 1 ) ); }
  auto NextIndex( int i ) const -> int           { return ( i + 1 ) & ( mCapacity - 1 ); }

  void assign( const Set& other )
  {
    if( this == &other )
      return;

    clear();
    for( const T& t : other )
      insert( t );
  }

  void swap( Set& other )
  {
    Tac::Swap( mSize, other.mSize );
    Tac::Swap( mCapacity, other.mCapacity );
    Tac::Swap( mNodes, other.mNodes );
  }

  void TEMP_ASSERT_OCCUPY()
  {
    int nOccupied{};
    for( int i{}; i < mCapacity; ++i )
    {

      Node& node{ mNodes[ i ] };
      if( node.mOccupied )
        ++nOccupied;
    }

    TAC_ASSERT(nOccupied == mSize);
  }

  int           mSize     {};
  int           mCapacity {}; // zero until the first insert, then always a power of two
  Node*         mNodes    {};
};

template< typename T>
Tac::Set< T>::Iterator Tac::Set< T>::begin()
{
  if( !mSize )
    return {};

  Iterator iter{ mNodes, mSize - 1 };
  while( !iter.mCur->mOccupied )
    iter.mCur++;

  return iter;
}

template< typename T>
Tac::Set< T>::ConstIterator Tac::Set< T>::begin() const
{
  if( !mSize )
    return {};

  ConstIterator iter{ mNodes, mSize - 1 };
  while( !iter.mCur->mOccupied )
    iter.mCur++;

  return iter;
}


template< typename T>
void Tac::Set< T>::Remove( const T& t )
{
  Node* node { FindNode( t ) };
  if( !node )
    return;

  *node = {};
  --mSize;

  // Shift back the nodes that probed past the one we just emptied
  const int mask { mCapacity - 1 };
  int iEmpty { ( int )( node - mNodes ) };
  for( int i { NextIndex( iEmpty ) }; mNodes[ i ].mOccupied; i = NextIndex( i ) )
  {
    // Distances are masked because the probe sequence can wrap around the end of the array
    const int distFromDesired { ( i - BaseIndex( mNodes[ i ].mHash ) ) & mask };
    const int distFromEmpty { ( i - iEmpty ) & mask };
    if( distFromDesired >= distFromEmpty )
    {
      mNodes[ iEmpty ] = Tac::move( mNodes[ i ] );
      mNodes[ i ] = {};
      iEmpty = i;
    }
  }
}

template< typename T>
auto Tac::Set<T>::FindNode( const T& t ) const -> const Node*
{
  if( !mSize )
    return nullptr;

  const Node& node { mNodes[ FindNodeIndex( t, Hash( t ) ) ] };
  return node.mOccupied ? &node : nullptr;
}

template< typename T>
auto Tac::Set<T>::FindNode( const T& t ) -> Node*
{
  return const_cast< Node* >( const_cast< const Set* >( this )->FindNode( t ) );
}

template< typename T>
auto Tac::Set<T>::FindNodeIndex( const T& t, HashValue hash ) const -> int
{
  int i { BaseIndex( hash ) };
  for( ;; )
  {
    const Node& node { mNodes[ i ] };
    if( !node.mOccupied || ( node.mHash == hash && node.mT == t ) )
      return i;

    i = NextIndex( i );
  }
}

template< typename T>
auto Tac::Set<T>::FindEmptyIndex( HashValue hash ) const -> int
{
  int i { BaseIndex( hash ) };
  while( mNodes[ i ].mOccupied )
    i = NextIndex( i );

  return i;
}


template< typename T>
bool Tac::Set<T>::insert( const T& t )
{
  const HashValue hash { Hash( t ) };
  Node* node { mCapacity ? &mNodes[ FindNodeIndex( t, hash ) ] : nullptr };
  if( node && node->mOccupied )
    return false;

  T newT { t }; // copy before growing, in case t refers to something stored in this set

  // We want to ensure that the array is at most half full, to better prevent collisions
  if( mSize + 1 > mCapacity / 2 )
  {
    Reserve( mCapacity + 1 ); // rounds up to the next power of two
    node = &mNodes[ FindEmptyIndex( hash ) ];
  }

  node->mOccupied = true;
  node->mHash = hash;
  node->mT = Tac::move( newT );
  mSize++;

  return true;
}

template< typename T>
void Tac::Set< T>::Reserve( int capacity )
{
  if( capacity <= mCapacity )
    return;

  const int oldCapacity { mCapacity };
  Node* oldNodes { mNodes };

  if( !mCapacity )
    mCapacity = 8;

  while( mCapacity < capacity )
    mCapacity *= 2; // stays a power of two

  mNodes = TAC_NEW Node[ mCapacity ];

  // The keys are already unique, so there is no need to compare or rehash them
  for( int i{}; i < oldCapacity; ++i )
    if( oldNodes[ i ].mOccupied )
      mNodes[ FindEmptyIndex( oldNodes[ i ].mHash ) ] = Tac::move( oldNodes[ i ] );

  TAC_DELETE[] oldNodes;
}


template< typename T>
void Tac::Set< T>::clear()
{
  mSize = 0;
  for( int i{}; i < mCapacity; ++i )
    mNodes[ i ] = {};
}

template< typename T>
void Tac::Set<T>::Iterator::operator ++()
{
  if( !mRemaining )
  {
    mCur = nullptr;
    return;
  }

  mCur++;
  while( !mCur->mOccupied )
    mCur++;

  mRemaining--;
}

template< typename T>
void Tac::Set<T>::ConstIterator::operator ++()
{
  if( !mRemaining )
  {
    mCur = nullptr;
    return;
  }

  mCur++;
  while( !mCur->mOccupied )
    mCur++;

  mRemaining--;
}

#endif
