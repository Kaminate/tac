#include "tac_components.h" // self-inc

namespace Tac
{

  void                      Components::Add( Component* component )
  {
    mComponents.push_back( component );
  }

  void                      Components::Clear()
  {
    mComponents.clear();
  }

  auto Components::begin() const -> Components::ConstIter { return mComponents.begin(); }

  auto Components::end() const -> Components::ConstIter   { return mComponents.end(); }

  auto Components::Remove( const ComponentInfo* entry ) -> Component*
  {
    for( auto it { mComponents.begin() }; it != mComponents.end(); ++it )
    {
      Component* component { *it };
      if( component->GetEntry() == entry )
      {
        mComponents.erase( it );
        return component;
      }
    }

    return nullptr;
  }

}
