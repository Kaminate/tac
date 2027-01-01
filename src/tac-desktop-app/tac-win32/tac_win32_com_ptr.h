#pragma once

#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h" // dynmc, Tac::move

#include <unknwn.h> // IUnknown
#include <guiddef.h>

namespace Tac
{
  // Wrapper for Com Object, similar to Microsoft::WRL::ComPtr
  template< typename T >
  struct PCom
  {
    // Constructors
    PCom() = default;

    PCom( T* ) = delete; // Because reference counting is unclear

    PCom( const PCom& other )
    {
      mT = other.mT;
      TryAddRef();
    }

    template< typename U >
    PCom( const PCom< U >& other )
    {
      mT = other.Get();
      TryAddRef();
    }

    PCom( PCom&& other ) noexcept
    {
      swap( other );
    }

    ~PCom()
    {
      TryRelease();
    }

    // IID_PPV_ARGS == iid(), ppv()
    auto iid() -> REFIID          { return __uuidof( *mT ); }
    auto ppv() -> void**          { return ( void** )ppt(); }
    auto ppt() -> T**             { TAC_ASSERT_MSG( !mT, "Overwriting pointer without releasing!" ); return &mT; }

    // Member functions
    auto Get() const -> dynmc T*     { return mT; }

    void swap( PCom& other )
    {
      T* t{ mT };
      mT = other.mT;
      other.mT = t;
    }

    // Query Interface

    template< typename U >
    auto QueryInterface() const -> PCom< U >
    {
      PCom< U > u;
      ( void )QueryInterface( u ); // assume E_NOINTERFACE on failure
      return u;
    }

    template< typename U >
    [[nodiscard]] auto QueryInterface( PCom<U>& u ) const -> HRESULT
    {
      // If the call to QueryInterface is successful, IUnknown::AddRef is automatically
      // called on the COM object. Otherwise, the pointed address is set to nullptr
      // If we are null, u is unchanged
      if( IUnknown * unknown { static_cast< IUnknown* >( mT ) } )
        return unknown->QueryInterface( u.iid(), u.ppv() );

      return E_POINTER;
    }

    // arrow operator

    auto operator ->() const -> dynmc T* { return mT; }

    // Conversion operators

    template< typename U > explicit operator U* ( ) const { return mT; }

    explicit operator bool() const { return mT; }

    // Comparison operators

    bool operator == ( const PCom& other ) const { return mT == other.mT; }
    bool operator == ( const T* t ) const        { return mT == t; }

    // Assignment operators

    template< typename U > void operator = ( U* ) = delete; // Because reference counting is unclear

    void operator = ( const PCom& other )
    {
      // AddRef the new before releasing the old, in case they are the same object
      PCom copy( other );
      swap( copy );
    }

    void operator = ( PCom&& other ) noexcept
    {
      PCom tmp( Tac::move( other ) );
      swap( tmp ); // Release the old one now
    }


  private:

    void TryAddRef()
    {
      // Cast is purely for syntax highlighting
      if( IUnknown * unknown{ static_cast< IUnknown* >( mT ) } )
        unknown->AddRef();
    }

    void TryRelease()
    {
      // Cast is purely for syntax highlighting
      if( IUnknown * unknown{ static_cast< IUnknown* >( mT ) } )
        unknown->Release();
    }
    
    T* mT {};
  };

} // namespace Tac

