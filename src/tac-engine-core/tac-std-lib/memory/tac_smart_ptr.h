#pragma once

#include "tac-std-lib/memory/tac_memory.h" // TAC_NEW/DELETE
#include "tac-std-lib/algorithm/tac_algorithm.h" // Swap

namespace Tac
{
  template< typename T >
  struct SmartPtr
  {
    SmartPtr() = default;
    SmartPtr( T* t ) : mT{ t }                { if( t ) mRefCounter = TAC_NEW int{ 1 }; }
    SmartPtr( SmartPtr&& s ) noexcept         { SwapWith( Tac::move( s ) ); }
    SmartPtr( const SmartPtr& s )
      : mRefCounter{ s.mRefCounter }
      , mT{ s.mT }                            { Increment(); }
    ~SmartPtr()                               { Decrement(); }

    void clear()                              { Decrement(); mT = nullptr; mRefCounter = nullptr; }
    auto Get() -> T*                          { return mT; }
    operator T* ()                            { return mT; }
    explicit operator bool() const            { return mT; }
    void operator = ( T* t )                  { SmartPtr tmp{ t }; SwapWith( Tac::move( tmp ) ); }
    void operator = ( SmartPtr&& s ) noexcept { SwapWith( Tac::move( s ) ); }
    void operator = ( const SmartPtr& s )     { SmartPtr tmp{ s }; SwapWith( Tac::move( tmp ) ); }
    auto operator ->() dynmc -> dynmc T*      { return mT; }
    auto operator ->() const -> const T*      { return mT; }
    bool operator == ( const SmartPtr& other ) const { return mT == other.mT; }
    bool operator == ( decltype( nullptr ) ) const { return !mT; }
    template< typename U > bool operator == ( U* t ) const { return mT == t; }

  private:

    void SwapWith( SmartPtr&& other )
    {
      Swap( mRefCounter, other.mRefCounter );
      Swap( mT, other.mT );
    }

    void Decrement()
    {
      if( !mRefCounter || --( *mRefCounter ) )
        return;

      TAC_DELETE mT;
      TAC_DELETE mRefCounter;
      mT = nullptr;
      mRefCounter = nullptr;
    }

    void Increment()
    {
      if( mRefCounter )
        ( *mRefCounter )++;
    }

    int* mRefCounter {};
    T*   mT          {};
  };

  template< typename T >
  struct SmartPtr< T[] >; // implement when needed, decl here to help compiler errors

  template< typename T >
  struct UniquePtr
  {
    UniquePtr() = default;
    UniquePtr( T* t ) : mT{ t }                 {}
    UniquePtr( UniquePtr&& u ) noexcept         { SwapWith( Tac::move( u ) ); }
    UniquePtr( const UniquePtr& ) = delete;
    ~UniquePtr()                                { static_assert( sizeof( T ) > 0 ); TAC_DELETE mT; }

    void clear()                                { static_assert( sizeof( T ) > 0 ); TAC_DELETE mT; mT = nullptr; }
    auto Get() dynmc -> dynmc T*                { return mT; }
    auto Get() const -> const T*                { return mT; }
    operator T* ()                              { return mT; }
    explicit operator bool() const              { return mT; }
    void operator = ( T* t )                    { UniquePtr tmp{ t }; SwapWith( Tac::move( tmp ) ); }
    void operator = ( UniquePtr&& u ) noexcept  { UniquePtr tmp{ Tac::move( u ) }; SwapWith( Tac::move( tmp ) ); }
    void operator = ( const UniquePtr& ) = delete;
    auto operator ->() dynmc -> dynmc T*        { return mT; }
    auto operator ->() const -> const T*        { return mT; }
    bool operator == ( const UniquePtr& other ) const { return mT == other.mT; }
    bool operator == ( decltype( nullptr ) ) const { return !mT; }
    template< typename U > bool operator == ( U* t ) const { return mT == t; }

  private:
    void SwapWith( UniquePtr&& other )          { Swap( mT, other.mT ); }

    T* mT {};
  };

  template< typename T >
  struct UniquePtr< T[] >
  {
    UniquePtr() = default;
    UniquePtr( T* t ) : mT{ t }                             {}
    UniquePtr( UniquePtr&& u ) noexcept                     { SwapWith( Tac::move( u ) ); }
    UniquePtr( const UniquePtr& ) = delete;
    ~UniquePtr()                                            { static_assert( sizeof( T ) > 0 ); TAC_DELETE[] mT; }

    template< typename U > UniquePtr( U* ) = delete;
    template< typename U > void operator = ( U* ) = delete;

    void clear()                                            { static_assert( sizeof( T ) > 0 ); TAC_DELETE[] mT; mT = nullptr; }
    auto Get() dynmc -> dynmc T*                            { return mT; }
    auto Get() const -> const T*                            { return mT; }
    explicit operator bool() const                          { return mT; }
    void operator = ( T* t )                                { UniquePtr tmp{ t }; SwapWith( Tac::move( tmp ) ); }
    void operator = ( UniquePtr&& u ) noexcept              { UniquePtr tmp{ Tac::move( u ) }; SwapWith( Tac::move( tmp ) ); }
    void operator = ( const UniquePtr& ) = delete;
    auto operator []( int i ) dynmc -> dynmc T&             { return mT[ i ]; }
    auto operator []( int i ) const -> const T&             { return mT[ i ]; }
    bool operator == ( const UniquePtr& other ) const { return mT == other.mT; }
    bool operator == ( decltype( nullptr ) ) const { return !mT; }
    template< typename U > bool operator == ( U* t ) const { return mT == t; }

  private:
    void SwapWith( UniquePtr&& other )                      { Swap( mT, other.mT ); }

    T* mT {};
  };

} // namespace Tac
