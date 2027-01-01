#pragma once

#include "tac-std-lib/memory/tac_memory.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h"
#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/algorithm/tac_algorithm.h" // Swap

#include <initializer_list>

namespace Tac
{
  template< typename T >
  struct Vector
  {
    Vector() = default;
    Vector( Vector&& v ) noexcept               { swap( v ); }
    Vector( const Vector& v )                   { assign( v.begin(), v.end() ); }
    explicit Vector( int size )                 { resize( size ); }
    Vector( int size, const T& initialValue )   { assign( size, initialValue ); }
    Vector( const T* tbegin, const T* tend )    { assign( tbegin, tend ); }
    Vector( std::initializer_list< T > ts )     { assign( ts.begin(), ts.end() ); }

    ~Vector()
    {
      clear();
      Deallocate( mTs );
      mTs = {};
      mTCapacity = {};
    }

    void operator =( Vector< T >&& v ) noexcept { swap( v ); }
    void operator =( const Vector< T >& v )     { if( &v != this ) assign( v.begin(), v.end() ); }

    void assign( const T* begin, const T* end )
    {
      if( Contains( begin ) )
      {
        Vector tmp( begin, end );
        swap( tmp );
        return;
      }

      const int n { ( int )( end - begin ) };
      clear();
      reserve( n );
      for( int i{}; i < n; ++i )
        TAC_PLACEMENT_NEW( &mTs[ i ] )T( begin[ i ] );
      mTCount = n;
    }

    void assign( int n, const T& t )
    {
      if( Contains( &t ) )
      {
        const T copy{ t };
        assign( n, copy );
        return;
      }

      clear();
      reserve( n );
      for( int i{}; i < n; ++i )
        TAC_PLACEMENT_NEW( &mTs[ i ] )T( t );
      mTCount = n;
    }

    void clear()
    {
      for( int i{}; i < mTCount; ++i )
        mTs[ i ].~T();

      mTCount = 0;
    }

    void push_back( T&& t )                     { emplace_back( Tac::move( t ) ); }
    void push_back( const T& t )                { emplace_back( t ); }

    template< class ... Args >
    auto emplace_back( Args&& ... args ) -> T&
    {
      if( mTCount < mTCapacity )
      {
        TAC_PLACEMENT_NEW( &mTs[ mTCount ] )T( Tac::forward< Args >( args )... );
      }
      else
      {
        const int newCapacity{ CalculateGrowth( mTCount + 1 ) };
        T* newTs{ ( T* )Allocate( sizeof( T ) * newCapacity, alignof( T ), TAC_STACK_FRAME ) };

        // Construct before moving the old elements: args may refer into mTs
        // (ie: v.push_back( v[ 0 ] )), which is still alive here
        TAC_PLACEMENT_NEW( &newTs[ mTCount ] )T( Tac::forward< Args >( args )... );

        for( int i{}; i < mTCount; ++i )
        {
          TAC_PLACEMENT_NEW( &newTs[ i ] )T( Tac::move( mTs[ i ] ) );
          mTs[ i ].~T();
        }
        Deallocate( mTs );
        mTs        = newTs;
        mTCapacity = newCapacity;
      }

      return mTs[ mTCount++ ];
    }

    void pop_back()
    {
      TAC_ASSERT( mTCount );
      mTs[ mTCount - 1 ].~T();
      mTCount--;
    }
    bool empty() const                          { return !mTCount; }
    auto size() const -> int                    { return mTCount; }
    auto capacity() const -> int                { return mTCapacity; }

    void resize( const int newSize )
    {
      for( int i{ newSize }; i < mTCount; ++i )
        mTs[ i ].~T();

      if( newSize > mTCapacity )
        reserve( CalculateGrowth( newSize ) );

      for( int i{ mTCount }; i < newSize; ++i )
        TAC_PLACEMENT_NEW( &mTs[ i ] )T();
      mTCount = newSize;
    }

    void resize( int newSize, const T value )
    {
      for( int i{ newSize }; i < mTCount; ++i )
        mTs[ i ].~T();

      if( newSize > mTCapacity )
        reserve( CalculateGrowth( newSize ) );

      for( int i{ mTCount }; i < newSize; ++i )
        TAC_PLACEMENT_NEW( &mTs[ i ] )T( value );
      mTCount = newSize;
    }

    void reserve( int capacity )
    {
      if( capacity <= mTCapacity )
        return;

      T* newTs{ ( T* )Allocate( sizeof( T ) * capacity, alignof( T ), TAC_STACK_FRAME ) };
      for( int i{}; i < mTCount; ++i )
      {
        T& newT{ newTs[ i ] };
        T& oldT{ mTs[ i ] };
        TAC_PLACEMENT_NEW( &newT )T( Tac::move( oldT ) );
        oldT.~T();
      }

      Deallocate( mTs );
      mTs = newTs;
      mTCapacity = capacity;
    }

    void ShrinkToFit()
    {
      if( mTCount == mTCapacity )
        return;

      Vector tmp;
      tmp.reserve( mTCount );
      for( int i{}; i < mTCount; ++i )
        tmp.emplace_back( Tac::move( mTs[ i ] ) );
      swap( tmp );
    }

    void swap( Vector<T>& other )
    {
      Swap( mTs, other.mTs );
      Swap( mTCount, other.mTCount );
      Swap( mTCapacity, other.mTCapacity );
    }

    // Is t one of our elements
    bool Contains( const T* t ) const
    {
      return mTCount && t >= mTs && t < mTs + mTCount;
    }

    auto CalculateGrowth( const int newSize ) const -> int
    {
      TAC_ASSERT( newSize > mTCapacity );
      const int grownCapacity{ int( mTCapacity * 1.5f ) + 1 };
      return newSize > grownCapacity ? newSize : grownCapacity;
    }

    auto begin() dynmc -> dynmc T*              { return mTs; };
    auto begin() const -> const T*              { return mTs; };
    auto end() dynmc -> dynmc T*                { return mTs + mTCount; };
    auto end() const -> const T*                { return mTs + mTCount; };
    auto front() dynmc -> dynmc T&              { TAC_ASSERT( mTCount ); return *mTs; }
    auto front() const -> const T&              { TAC_ASSERT( mTCount ); return *mTs; }
    auto back() dynmc -> dynmc T&               { TAC_ASSERT( mTCount ); return mTs[ mTCount - 1 ]; }
    auto back() const -> const T&               { TAC_ASSERT( mTCount ); return mTs[ mTCount - 1 ]; }
    auto data() dynmc -> dynmc T*               { return mTs; }
    auto data() const -> const T*               { return mTs; }

    // why do i use this fn?
    //T*       insert( T* pos, std::initializer_list< T > ts )
    //{
    //  const int iPos { int( pos - mTs ) };
    //  const int moveCount { mTCount - iPos };
    //  reserve( mTCount + ( int )ts.size() );
    //  pos = mTs + iPos;
    //  for( int i{}; i < moveCount; ++i )
    //    pos[ ts.size() + moveCount - i - 1 ] = Tac::move( pos[ moveCount - i - 1 ] );
    //  for( auto it : ts )
    //    *pos++ = it;
    //  mTCount += ( int )ts.size();
    //  return mTs + iPos;
    //}

    auto operator[]( int i ) dynmc -> dynmc T&  { TAC_ASSERT_INDEX( i, mTCount ); return mTs[ i ]; }
    auto operator[]( int i ) const -> const T&  { TAC_ASSERT_INDEX( i, mTCount ); return mTs[ i ]; }

    T*       mTs        {};
    int      mTCount    {};
    int      mTCapacity {};
  };

  template< typename T, typename U >
  auto Erase( Vector< T >& ts, const U value ) -> int
  {
    const int n{ ts.size() };
    int kept{};
    for( int i{}; i < n; ++i )
    {
      if( ts[ i ] == value )
        continue;

      if( kept != i )
        ts[ kept ] = Tac::move( ts[ i ] );
      ++kept;
    }

    while( ts.size() > kept )
      ts.pop_back();

    return n - kept;
  }

  template< typename T >
  bool operator == ( const Vector<T>& a, const Vector<T>& b )
  {
    const int n { a.size() };
    if( n != b.size() )
      return false;

    for( int i{}; i < n; ++i )
      if( a[ i ] != b[ i ] )
        return false;

    return true;
  }

  template< typename T >
  bool operator != ( const Vector<T>& a, const Vector<T>& b )
  {
    return !( a == b );
  }

} // namespace Tac
