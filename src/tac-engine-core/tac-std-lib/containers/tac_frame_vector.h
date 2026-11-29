// This is a Vector that uses frame memory for allocation

#pragma once

#if TAC_SHOULD_IMPORT_STD()
  import std;
#else
  #include <initializer_list>
#endif

#include "tac-engine-core/framememory/tac_frame_memory.h"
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

      FrameMemoryVector( int size, T initialValue )
      {
        resize( size );
        for( int i{}; i < size; ++i )
          mTs[ i ] = initialValue;
      }

      FrameMemoryVector( T* tbegin, T* tend )
      {
        int size { ( int )( tend - tbegin ) };
        resize( size );
        for( int i{}; i < size; ++i )
          mTs[ i ] = tbegin[ i ];
      }

      FrameMemoryVector( std::initializer_list< T > ts )
      {
        resize( ( int )ts.size() );
        int i{};
        for( T t : ts )
          mTs[ i++ ] = t;
      }

      void push_back( const T& t )
      {
        const int newSize { mTCount + 1 };
        if( newSize > mTCapacity )
          reserve( int( newSize * 1.5f ) );
        mTs[ mTCount++ ] = t;
      }

      void resize( int newSize )
      {
        if( newSize > mTCount )
          reserve( newSize );
        mTCount = newSize;
      }

      void reserve( int capacity )
      {
        if( capacity < mTCapacity )
          return;
        auto newTs { ( T* )FrameMemoryAllocate( sizeof( T ) * capacity ) };
        for( int i{}; i < mTCount; ++i )
          newTs[ i ] = Tac::move( mTs[i ] ); // std::move( mTs[ i ] );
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

