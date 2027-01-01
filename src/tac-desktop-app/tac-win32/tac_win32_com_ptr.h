#pragma once

#include "tac-std-lib/preprocess/tac_preprocessor.h" // Tac::move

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

    // why delete this?
    PCom( T* ) = delete;

    PCom( const PCom& other )
    {
      mT = other.mT;
      TryAddRef();
    }

    PCom( PCom&& other ) noexcept
    {
      swap( ( PCom&& )other );
    }

    ~PCom()
    {
      TryRelease();
    }

    // IID_PPV_ARGS == iid(), ppv()
    auto iid() -> REFIID          { return __uuidof( *mT ); }
    auto ppv() -> void**          { return ( void** )&mT; }

    // Member functions
    auto CreateAddress() -> T** { return &mT; } // used during creation by a typed api
    auto Get() dynmc -> dynmc T*     { return mT; }
    // Even though this member fn is const, it returns a non-const T* because id3d12 objects are
    // not necessarily const-correct...
    auto Get() const -> dynmc T*     { return mT; }

    void swap( PCom&& other )
    {
      T* t{ mT };
      mT = other.mT;
      other.mT = t;
    }

    // Query Interface

    template< typename U >
    auto QueryInterface() -> PCom< U >
    {
      PCom< U > u;
      QueryInterface( u );
      return u;
    }

    template< typename U >
    void QueryInterface( PCom<U>& u )
    {
      // If the call to QueryInterface is successful, IUnknown::AddRef is automatically
      // called on the COM object. Otherwise, the pointed address is set to nullptr
      if( IUnknown * unknown { static_cast< IUnknown* >( mT ) } )
        unknown->QueryInterface( u.iid(), u.ppv() );
    }

    // arrow oprator

    auto operator ->() dynmc -> dynmc T* { return mT; }

    // Even though this member fn is const, it returns a non-const T* because id3d12 objects are
    // not necessarily const-correct...
    auto operator ->() const -> dynmc T* { return mT; }

    // Conversion operators

    template< typename U > explicit operator U* ( ) const { return static_cast< U* >( mT ); }

    explicit operator bool() const { return mT; }

    // Comparison operators

    bool operator == ( const PCom& other ) const { return mT == other.mT; }
    bool operator == ( const T* t ) const        { return mT == t; }

    // Assignment operators

    //void operator = (T*) = delete;
    // im undeleting this idk why it was deleted
    void operator = ( T* t )
    {
      // AddRef the new before releasing the old, in case they are the same object
      PCom old;
      old.mT = mT;
      mT = t;
      TryAddRef();
    }

    void operator = ( const PCom& other ) { *this = other.mT; }

    void operator = ( PCom&& other ) noexcept
    {
      swap( Tac::move( other ) );
    }


  private:

    void TryAddRef()
    {
      if( IUnknown * unknown{ static_cast< IUnknown* >( mT ) } )
        unknown->AddRef();
    }

    void TryRelease()
    {
      if( IUnknown * unknown{ static_cast< IUnknown* >( mT ) } )
        unknown->Release();
    }
    
    T* mT {};
  };

} // namespace Tac

