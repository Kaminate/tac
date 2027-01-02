// This file implements a hash map, using linear probing to be cache-friendly.
//
// Iteration order is unspecified.
// Inserting or erasing can move entries, so don't hold on to pointers or iterators.

#pragma once

#include "tac-std-lib/algorithm/tac_algorithm.h" // Swap
#include "tac-std-lib/dataprocess/tac_hash.h"
#include "tac-std-lib/memory/tac_memory.h"
#include "tac-std-lib/containers/tac_optional.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h"

namespace Tac
{
  template< typename TKey, typename TVal >
  struct Map;
}

template< typename TKey, typename TVal >
struct Tac::Map
{
  struct Pair
  {
    TKey first  {}; // named to match std::pair
    TVal second {};
  };

  struct Node
  {
    HashValue mHash     {};
    Pair      mPair     {};
    bool      mOccupied {};
  };

  struct ConstIterator
  {
    bool operator ==( const ConstIterator& ) const = default;
    void operator ++();
    auto operator *() const -> const Pair&            { return mCur->mPair; }
    auto operator ->() const -> const Pair*           { return &mCur->mPair; }
    explicit operator bool() const                    { return mCur && mCur->mOccupied; }
    auto GetValue() const -> const TVal&              { return mCur->mPair.second; }

    const Node* mCur       {};
    int         mRemaining {};
  };

  struct Iterator
  {
    bool operator ==( const Iterator& ) const = default;
    void operator ++();
    auto operator *() const -> Pair&                  { return mCur->mPair; }
    auto operator ->() const -> Pair*                 { return &mCur->mPair; }
    explicit operator bool() const                    { return mCur && mCur->mOccupied; }
    auto GetValue() const -> dynmc TVal&              { return mCur->mPair.second; }

    Node* mCur       {};
    int   mRemaining {};
  };

  Map() = default;
  Map( Map&& other ) : Map()                     { swap( other ); }
  Map( const Map& other ) : Map()                { assign( other ); }
  ~Map()                                         { TAC_DELETE[] mNodes; }

  auto begin() -> Iterator;
  auto end() -> Iterator                         { return {}; }
  auto begin() const -> ConstIterator;
  auto end() const -> ConstIterator              { return {}; }

  void erase( const TKey& );
  bool contains( const TKey& key ) const         { return FindNode( key ); }
  void Reserve( int );
  void clear();
  auto size() const -> int                       { return mSize; }
  bool empty() const                             { return !mSize; }
  auto Find( const TKey& ) -> Iterator;
  auto Find( const TKey& ) const -> ConstIterator;
  auto FindVal( const TKey& ) const -> Optional< TVal >;
  void insert_or_assign( const TKey&, TVal );
  auto operator[]( const TKey& ) -> TVal&;
  void operator = ( Map&& m )                    { Map tmp( Tac::move( m ) ); swap( tmp ); }
  void operator = ( const Map& m )               { assign( m ); }

private:
  auto OccupyNode( const TKey& ) dynmc -> dynmc Node*;
  auto FindNode( const TKey& ) dynmc -> dynmc Node*; // null if not found
  auto FindNode( const TKey& ) const -> const Node*;
  auto FindNodeIndex( const TKey&, HashValue ) const -> int;
  auto FindEmptyIndex( HashValue ) const -> int;
  auto BaseIndex( HashValue hash ) const -> int  { return ( int )( hash & ( HashValue )( mCapacity - 1 ) ); }
  auto NextIndex( int i ) const -> int           { return ( i + 1 ) & ( mCapacity - 1 ); }
  void assign( const Map& );

  void swap( Map& other )
  {
    Tac::Swap( mSize, other.mSize );
    Tac::Swap( mCapacity, other.mCapacity );
    Tac::Swap( mNodes, other.mNodes );
  }

  int   mSize     {};
  int   mCapacity {}; // zero until the first insert, then always a power of two
  Node* mNodes    {};
};

template< typename TKey, typename TVal >
auto Tac::Map< TKey, TVal >::begin() const -> Map< TKey, TVal >::ConstIterator
{
  if( !mSize )
    return {};

  ConstIterator iter{ mNodes, mSize - 1 };
  while( !iter.mCur->mOccupied )
    iter.mCur++;

  return iter;
}

template< typename TKey, typename TVal >
auto Tac::Map< TKey, TVal >::begin() -> Map< TKey, TVal >::Iterator
{
  if( !mSize )
    return {};

  Iterator iter{ mNodes, mSize - 1 };
  while( !iter.mCur->mOccupied )
    iter.mCur++;

  return iter;
}

template< typename TKey, typename TVal >
void Tac::Map< TKey, TVal >::erase( const TKey& key )
{
  Node* node { FindNode( key ) };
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

template< typename TKey, typename TVal >
auto Tac::Map<TKey, TVal>::OccupyNode( const TKey& key ) dynmc -> dynmc Map<TKey, TVal>::Node*
{
  const HashValue hash { Hash( key ) };
  Node* node { mCapacity ? &mNodes[ FindNodeIndex( key, hash ) ] : nullptr };
  if( node && node->mOccupied )
    return node;

  TKey newKey { key }; // copy before growing, in case key refers to something stored in this map

  // We want to ensure that the array is at most half full, to better prevent collisions
  if( mSize + 1 > mCapacity / 2 )
  {
    Reserve( mCapacity + 1 ); // rounds up to the next power of two
    node = &mNodes[ FindEmptyIndex( hash ) ];
  }

  node->mOccupied = true;
  node->mHash = hash;
  node->mPair.first = Tac::move( newKey );
  mSize++;

  return node;
}

template< typename TKey, typename TVal >
auto Tac::Map<TKey, TVal>::FindNode( const TKey& key ) const -> const Node*
{
  if( !mSize )
    return nullptr;

  const Node& node { mNodes[ FindNodeIndex( key, Hash( key ) ) ] };
  return node.mOccupied ? &node : nullptr;
}

template< typename TKey, typename TVal >
auto Tac::Map<TKey, TVal>::FindNode( const TKey& key ) dynmc -> dynmc Node*
{
  return const_cast< Node* >( const_cast< const Map* >( this )->FindNode( key ) );
}

template< typename TKey, typename TVal >
auto Tac::Map<TKey, TVal>::FindNodeIndex( const TKey& key, HashValue hash ) const -> int
{
  int i { BaseIndex( hash ) };
  for( ;; )
  {
    const Node& node { mNodes[ i ] };
    if( !node.mOccupied || ( node.mHash == hash && node.mPair.first == key ) )
      return i;

    i = NextIndex( i );
  }
}

template< typename TKey, typename TVal >
auto Tac::Map<TKey, TVal>::FindEmptyIndex( HashValue hash ) const -> int
{
  int i { BaseIndex( hash ) };
  while( mNodes[ i ].mOccupied )
    i = NextIndex( i );

  return i;
}

template< typename TKey, typename TVal >
void Tac::Map< TKey, TVal >::Reserve( int capacity )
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

template< typename TKey, typename TVal >
void Tac::Map< TKey, TVal >::insert_or_assign( const TKey& key, TVal val )
{
  Node* node { OccupyNode( key ) };
  node->mPair.second = Tac::move( val );
}

template< typename TKey, typename TVal >
auto Tac::Map< TKey, TVal >::operator[]( const TKey& key ) -> TVal&
{
  Node* node { OccupyNode( key ) };
  return node->mPair.second;
}

template< typename TKey, typename TVal >
void Tac::Map<TKey, TVal>::assign( const Map& other )
{
  if( this == &other )
    return;

  clear();
  for( const Pair& pair : other )
    insert_or_assign( pair.first, pair.second );
}


template< typename TKey, typename TVal >
void Tac::Map< TKey, TVal >::clear()
{
  mSize = 0;
  for( int i{}; i < mCapacity; ++i )
    mNodes[ i ] = {};
}


template< typename TKey, typename TVal >
auto Tac::Map< TKey, TVal >::Find( const TKey& key ) -> Map< TKey, TVal >::Iterator
{
  Node* node { FindNode( key ) };
  return node ? Iterator{ .mCur { node } } : Iterator{};
}

template< typename TKey, typename TVal >
auto Tac::Map< TKey, TVal >::Find( const TKey& key ) const -> Map< TKey, TVal >::ConstIterator
{
  const Node* node { FindNode( key ) };
  return node ? ConstIterator{ .mCur { node } } : ConstIterator{};
}

template< typename TKey, typename TVal >
auto Tac::Map<TKey, TVal>::FindVal( const TKey& key ) const -> Optional< TVal >
{
  const Node* node { FindNode( key ) };
  return node ? Optional( node->mPair.second ) : Optional<TVal>{};
}

template< typename TKey, typename TVal >
void Tac::Map<TKey, TVal>::Iterator::operator ++()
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

template< typename TKey, typename TVal >
void Tac::Map<TKey, TVal>::ConstIterator::operator ++()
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
