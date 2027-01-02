// This file implements the hash table shared by Map and Set, using linear probing to be cache-friendly.
//
// Iteration order is unspecified.
// Inserting or erasing can move entries, so don't hold on to pointers or iterators.

#pragma once

#include "tac-std-lib/algorithm/tac_algorithm.h" // Swap
#include "tac-std-lib/dataprocess/tac_hash.h"
#include "tac-std-lib/memory/tac_memory.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h"

namespace Tac
{
  // TGetKey::Get( entry ) returns a reference to the key stored in a TEntry
  template< typename TKey, typename TEntry, typename TGetKey >
  struct HashTable;
}

template< typename TKey, typename TEntry, typename TGetKey >
struct Tac::HashTable
{
  struct Node
  {
    HashValue mHash     {};
    TEntry    mEntry    {};
    bool      mOccupied {};
  };

  // TNode is either Node or const Node, the returned references are const to match
  template< typename TNode >
  struct Iter
  {
    bool operator ==( const Iter& ) const = default;
    void operator ++();
    auto operator *() const -> auto&              { return mCur->mEntry; }
    auto operator ->() const -> auto*             { return &mCur->mEntry; }
    explicit operator bool() const                { return mCur && mCur->mOccupied; }
    auto GetValue() const -> auto&                { return mCur->mEntry.second; } // Map only

    TNode* mCur       {};
    int    mRemaining {};
  };

  using Iterator = Iter< Node >;
  using ConstIterator = Iter< const Node >;

  HashTable() = default;
  HashTable( HashTable&& other ) : HashTable()       { swap( other ); }
  HashTable( const HashTable& other ) : HashTable()  { assign( other ); }
  ~HashTable()                                       { TAC_DELETE[] mNodes; }

  auto begin() -> Iterator                       { return Begin< Node >(); }
  auto end() -> Iterator                         { return {}; }
  auto begin() const -> ConstIterator            { return Begin< const Node >(); }
  auto end() const -> ConstIterator              { return {}; }

  void erase( const TKey& );
  bool contains( const TKey& key ) const         { return FindNode( key ); }
  void Reserve( int );
  void clear();
  auto size() const -> int                       { return mSize; }
  bool empty() const                             { return !mSize; }
  void operator = ( HashTable&& other )          { HashTable tmp( Tac::move( other ) ); swap( tmp ); }
  void operator = ( const HashTable& other )     { assign( other ); }

protected:
  auto OccupyNode( const TKey& ) dynmc -> dynmc Node*; // finds the node, or adds one with a default value
  auto FindNode( const TKey& ) dynmc -> dynmc Node*; // null if not found
  auto FindNode( const TKey& ) const -> const Node*;

  int   mSize     {};
  int   mCapacity {}; // zero until the first insert, then always a power of two
  Node* mNodes    {};

private:
  template< typename TNode >
  auto Begin() const -> Iter< TNode >;
  auto FindNodeIndex( const TKey&, HashValue ) const -> int;
  auto FindEmptyIndex( HashValue ) const -> int;
  auto BaseIndex( HashValue hash ) const -> int  { return ( int )( hash & ( HashValue )( mCapacity - 1 ) ); }
  auto NextIndex( int i ) const -> int           { return ( i + 1 ) & ( mCapacity - 1 ); }
  void assign( const HashTable& );

  void swap( HashTable& other )
  {
    Tac::Swap( mSize, other.mSize );
    Tac::Swap( mCapacity, other.mCapacity );
    Tac::Swap( mNodes, other.mNodes );
  }
};

template< typename TKey, typename TEntry, typename TGetKey >
template< typename TNode >
auto Tac::HashTable< TKey, TEntry, TGetKey >::Begin() const -> Iter< TNode >
{
  if( !mSize )
    return {};

  Iter< TNode > iter{ mNodes, mSize - 1 };
  while( !iter.mCur->mOccupied )
    iter.mCur++;

  return iter;
}

template< typename TKey, typename TEntry, typename TGetKey >
void Tac::HashTable< TKey, TEntry, TGetKey >::erase( const TKey& key )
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

template< typename TKey, typename TEntry, typename TGetKey >
auto Tac::HashTable< TKey, TEntry, TGetKey >::OccupyNode( const TKey& key ) dynmc -> dynmc Node*
{
  const HashValue hash { Hash( key ) };
  Node* node { mCapacity ? &mNodes[ FindNodeIndex( key, hash ) ] : nullptr };
  if( node && node->mOccupied )
    return node;

  TKey newKey { key }; // copy before growing, in case key refers to something stored in this table

  // We want to ensure that the array is at most half full, to better prevent collisions
  if( mSize + 1 > mCapacity / 2 )
  {
    Reserve( mCapacity + 1 ); // rounds up to the next power of two
    node = &mNodes[ FindEmptyIndex( hash ) ];
  }

  node->mOccupied = true;
  node->mHash = hash;
  TGetKey::Get( node->mEntry ) = Tac::move( newKey );
  mSize++;

  return node;
}

template< typename TKey, typename TEntry, typename TGetKey >
auto Tac::HashTable< TKey, TEntry, TGetKey >::FindNode( const TKey& key ) const -> const Node*
{
  if( !mSize )
    return nullptr;

  const Node& node { mNodes[ FindNodeIndex( key, Hash( key ) ) ] };
  return node.mOccupied ? &node : nullptr;
}

template< typename TKey, typename TEntry, typename TGetKey >
auto Tac::HashTable< TKey, TEntry, TGetKey >::FindNode( const TKey& key ) dynmc -> dynmc Node*
{
  return const_cast< Node* >( const_cast< const HashTable* >( this )->FindNode( key ) );
}

template< typename TKey, typename TEntry, typename TGetKey >
auto Tac::HashTable< TKey, TEntry, TGetKey >::FindNodeIndex( const TKey& key, HashValue hash ) const -> int
{
  int i { BaseIndex( hash ) };
  for( ;; )
  {
    const Node& node { mNodes[ i ] };
    if( !node.mOccupied || ( node.mHash == hash && TGetKey::Get( node.mEntry ) == key ) )
      return i;

    i = NextIndex( i );
  }
}

template< typename TKey, typename TEntry, typename TGetKey >
auto Tac::HashTable< TKey, TEntry, TGetKey >::FindEmptyIndex( HashValue hash ) const -> int
{
  int i { BaseIndex( hash ) };
  while( mNodes[ i ].mOccupied )
    i = NextIndex( i );

  return i;
}

template< typename TKey, typename TEntry, typename TGetKey >
void Tac::HashTable< TKey, TEntry, TGetKey >::Reserve( int capacity )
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

template< typename TKey, typename TEntry, typename TGetKey >
void Tac::HashTable< TKey, TEntry, TGetKey >::assign( const HashTable& other )
{
  if( this == &other )
    return;

  clear();
  for( const TEntry& entry : other )
    OccupyNode( TGetKey::Get( entry ) )->mEntry = entry;
}

template< typename TKey, typename TEntry, typename TGetKey >
void Tac::HashTable< TKey, TEntry, TGetKey >::clear()
{
  mSize = 0;
  for( int i{}; i < mCapacity; ++i )
    mNodes[ i ] = {};
}

template< typename TKey, typename TEntry, typename TGetKey >
template< typename TNode >
void Tac::HashTable< TKey, TEntry, TGetKey >::Iter< TNode >::operator ++()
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
