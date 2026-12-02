#pragma once

#include "tac-std-lib/preprocess/tac_preprocessor.h"
#include "tac-std-lib/memory/tac_memory.h"

namespace Tac
{

  template< typename T, int N >
  struct RingArray
  {
    RingArray()                  { mTs = TAC_NEW T[ N ]; }
    ~RingArray()                 { TAC_DELETE[] mTs; }
    auto size() const -> int     { return mSize; }
    auto capacity() const -> int { return N; }
    auto back() -> T&            { return mTs[ ( mIndex + mSize - 1 + N ) % N ]; }
    auto front() -> T&           { return mTs[ mIndex ]; }
    void clear()                 { mSize = 0; mIndex = 0; }
    void push_back( const T& );
    void push_front( const T& );
    auto pop_front() -> T;
    auto pop_back() -> T;
    auto operator[]( int ) -> T&;

  private:

    void DecrementIndex()        { mIndex = ( mIndex - 1 + N ) % N; }
    void IncrementIndex()        { mIndex = ( mIndex + 1 ) % N; }

    T*   mTs    {};
    int  mSize  {};
    int  mIndex {};
  };

  template< typename T, int N >
  void RingArray<T,N>::push_back( const T& t )
  {
    TAC_ASSERT( mSize < N );
    mSize++;
    back() = t;
  }

  template< typename T, int N >
  void RingArray<T,N>::push_front( const T& t )
  {
    TAC_ASSERT( mSize < N );
    DecrementIndex();
    front() = t;
    mSize++;
  }

  template< typename T, int N >
  auto RingArray<T,N>::pop_front() -> T
  {
    TAC_ASSERT( mSize );
    T t { front() };
    IncrementIndex();
    mSize--;
    return t;
  }

  template< typename T, int N >
  auto RingArray<T,N>::pop_back() -> T
  {
    TAC_ASSERT( mSize );
    T t { back() };
    mSize--;
    return t;
  }

  template< typename T, int N >
  auto RingArray<T,N>::operator[]( int i ) -> T&
  {
    // cool or evil?
    return mTs[ ( mIndex + i + N ) % N ];
  }


 } // namespace Tac

