// This is a Vector that uses frame memory for allocation
//
// Elements are constructed, but never destructed, because the frame memory may have already been
// reused by then. So an element that owns heap memory ( ie: String ) leaks it.

#pragma once

#include <initializer_list>

#include "tac-engine-core/framememory/tac_frame_memory.h"
#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/memory/tac_memory.h" // TAC_PLACEMENT_NEW
#include "tac-std-lib/preprocess/tac_preprocessor.h"

namespace Tac
{
    template< typename T >
    struct FrameMemoryVector
    {
      FrameMemoryVector() = default;

      template< typename Iterator >
      FrameMemoryVector( Iterator iBegin, Iterator iEnd )
      {
        while( iBegin != iEnd )
        {
          push_back( *iBegin );
          ++iBegin;
        }
      }

      FrameMemoryVector( int size )
      {
        resize( size );
      }

      FrameMemoryVector( int size, const T& initialValue )
      {
        reserve( size );
        for( int i{}; i < size; ++i )
          push_back( initialValue );
      }

      FrameMemoryVector( T* tbegin, T* tend )
      {
        int size { ( int )( tend - tbegin ) };
        reserve( size );
        for( int i{}; i < size; ++i )
          push_back( tbegin[ i ] );
      }

      FrameMemoryVector( std::initializer_list< T > ts )
      {
        reserve( ( int )ts.size() );
        for( const T& t : ts )
          push_back( t );
      }

      void push_back( const T& t )
      {
        T copy( t ); // t may be one of our elements, which reserve moves from
        const int newSize { mTCount + 1 };
        if( newSize > mTCapacity )
          reserve( int( newSize * 1.5f ) );
        TAC_PLACEMENT_NEW( &mTs[ mTCount++ ] )T( Tac::move( copy ) );
      }

      void resize( int newSize )
      {
        if( newSize > mTCount )
          reserve( newSize );
        for( int i{ mTCount }; i < newSize; ++i )
          TAC_PLACEMENT_NEW( &mTs[ i ] )T();
        mTCount = newSize;
      }

      void reserve( int capacity )
      {
        if( capacity <= mTCapacity )
          return;
        auto newTs { ( T* )FrameMemoryAllocate( sizeof( T ) * capacity, alignof( T ) ) };
        for( int i{}; i < mTCount; ++i )
          TAC_PLACEMENT_NEW( &newTs[ i ] )T( Tac::move( mTs[ i ] ) );
        mTs = newTs;
        mTCapacity = capacity;
      }

      void clear()                                { mTs = nullptr; mTCount = 0; mTCapacity = 0; }
      auto size() const -> int                    { return mTCount; }
      void pop_back()                             { TAC_ASSERT( mTCount ); mTCount--; }
      bool empty() const                          { return !mTCount; }
      auto begin() dynmc -> dynmc T*              { return mTs; };
      auto begin() const -> const T*              { return mTs; };
      auto end() dynmc -> dynmc T*                { return mTs + mTCount; };
      auto end() const -> const T*                { return mTs + mTCount; };
      auto front() -> T&                          { return *begin(); }
      auto back() -> T&                           { return mTs[ mTCount - 1 ]; }
      auto data() -> T*                           { return mTs; }
      auto data() const -> const T*               { return mTs; }
      auto operator []( int i ) dynmc -> dynmc T& { return mTs[ i ]; }
      auto operator []( int i ) const -> const T& { return mTs[ i ]; }

      T*       mTs        {};
      int      mTCount    {};
      int      mTCapacity {};
    };
} // namespace Tac

