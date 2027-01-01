#pragma once

#include "tac-ecs/entity/tac_entity.h"
#include "tac-std-lib/containers/tac_set.h"
#include "tac-std-lib/memory/tac_memory.h"

namespace Tac
{
  enum IterateFlags
  {
    kIterateDefault         = 0,
    kIterateIncludeInactive = 1 << 0,
  };

  template< typename T >
  struct ComponentPool
  {
    using SetIterator = Set< T* >::ConstIterator;

    struct Iterator
    {
      auto operator *() const -> T*                { return *mCur; }
      void operator ++()                           { ++mCur; SkipInactive(); }
      bool operator ==( const Iterator& it ) const { return mCur == it.mCur; }

      void SkipInactive()
      {
        if( !( mFlags & kIterateIncludeInactive ) )
          while( !( mCur == mEnd ) && !( *mCur )->mEntity->mActive )
            ++mCur;
      }

      SetIterator  mCur;
      SetIterator  mEnd;
      IterateFlags mFlags;
    };

    struct Range
    {
      auto begin() const -> Iterator { Iterator it{ mBegin, mEnd, mFlags }; it.SkipInactive(); return it; }
      auto end() const -> Iterator   { return { mEnd, mEnd, mFlags }; }

      SetIterator  mBegin;
      SetIterator  mEnd;
      IterateFlags mFlags;
    };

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

    auto Iterate( IterateFlags flags = kIterateDefault ) const -> Range
    {
      return { mComponents.begin(), mComponents.end(), flags };
    }

    auto FindAny() const -> T*
    {
      for( T* component : Iterate() )
        return component;

      return nullptr;
    }

  private:
    Set< T* > mComponents;
  };
} // namespace Tac
