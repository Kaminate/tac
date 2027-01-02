// This file implements a hash set, see tac_hash_table.h
//
// Iteration order is unspecified.
// Inserting or erasing can move entries, so don't hold on to pointers or iterators.

#pragma once

#include "tac-std-lib/containers/tac_hash_table.h"

namespace Tac
{
  struct SetGetKey
  {
    static auto Get( auto& t ) -> auto& { return t; }
  };

  template< typename T >
  struct Set;
}

template< typename T >
struct Tac::Set : public HashTable< T, T, SetGetKey >
{
  using Base = HashTable< T, T, SetGetKey >;
  using ConstIterator = Base::ConstIterator;
  using Iterator = ConstIterator; // modifying an element in place would leave it in the wrong node

  Set() = default;

  auto begin() const -> ConstIterator  { return Base::begin(); }
  auto end() const -> ConstIterator    { return Base::end(); }
  void Remove( const T& t )            { this->erase( t ); }
  bool Contains( const T& t ) const    { return this->contains( t ); }
  bool insert( const T& ); // returns false if it was already in the set
};

template< typename T >
bool Tac::Set< T >::insert( const T& t )
{
  const int oldSize { this->mSize };
  this->OccupyNode( t );
  return this->mSize != oldSize;
}
