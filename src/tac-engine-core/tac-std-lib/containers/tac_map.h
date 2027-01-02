// This file implements a hash map, see tac_hash_table.h
//
// Iteration order is unspecified.
// Inserting or erasing can move entries, so don't hold on to pointers or iterators.

#pragma once

#include "tac-std-lib/containers/tac_hash_table.h"
#include "tac-std-lib/containers/tac_optional.h"

namespace Tac
{
  template< typename TKey, typename TVal >
  struct MapPair
  {
    TKey first  {}; // named to match std::pair
    TVal second {};
  };

  struct MapGetKey
  {
    static auto Get( auto& pair ) -> auto& { return pair.first; }
  };

  template< typename TKey, typename TVal >
  struct Map;
}

template< typename TKey, typename TVal >
struct Tac::Map : public HashTable< TKey, MapPair< TKey, TVal >, MapGetKey >
{
  using Pair = MapPair< TKey, TVal >;
  using Base = HashTable< TKey, Pair, MapGetKey >;
  using Iterator = Base::Iterator;
  using ConstIterator = Base::ConstIterator;

  Map() = default;

  auto Find( const TKey& key ) -> Iterator             { return { this->FindNode( key ) }; }
  auto Find( const TKey& key ) const -> ConstIterator  { return { this->FindNode( key ) }; }
  auto FindVal( const TKey& ) const -> Optional< TVal >;
  void insert_or_assign( const TKey& key, TVal val )   { ( *this )[ key ] = Tac::move( val ); }
  auto operator[]( const TKey& key ) -> TVal&          { return this->OccupyNode( key )->mEntry.second; }
};

template< typename TKey, typename TVal >
auto Tac::Map< TKey, TVal >::FindVal( const TKey& key ) const -> Optional< TVal >
{
  const auto* node { this->FindNode( key ) };
  return node ? Optional( node->mEntry.second ) : Optional< TVal >{};
}
