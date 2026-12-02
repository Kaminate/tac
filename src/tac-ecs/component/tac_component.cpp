#include "tac_component.h" // self-inc

#include "tac-ecs/component/tac_component_registry.h"

namespace Tac
{
  void Component::CopyFrom( const Component* component )
  {
    const ComponentInfo* entry{ GetEntry() };
    entry->mMetaType->Copy(
      MetaType::CopyParams
      {
        .mDst { this },
        .mSrc { component },
      } );
  }
}

