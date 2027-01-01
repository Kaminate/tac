#pragma once

#include "tac-std-lib/containers/tac_set.h"
#include "tac-std-lib/memory/tac_memory.h"

namespace Tac
{
  template< typename T >
  struct ComponentPool
  {
    auto Create() -> T*
    {
      T* component{ TAC_NEW T };
      mComponents.insert( component );
      return component;
    }

    void Destroy( T* component )
    {
      mComponents.erase( component );
      TAC_DELETE component;
    }

    template< typename Fn >
    void ForEach( Fn&& fn ) const
    {
      for( T* component : mComponents )
        if( component->mEntity->mActive )
          fn( component );
    }

    auto GetFirst() const -> T*
    {
      for( T* component : mComponents )
        if( component->mEntity->mActive )
          return component;

      return nullptr;
    }

    Set< T* > mComponents;
  };
} // namespace Tac
