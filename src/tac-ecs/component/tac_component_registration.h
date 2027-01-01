#pragma once

#include "tac-ecs/component/tac_component_pool.h"
#include "tac-ecs/component/tac_component_registry.h"
#include "tac-ecs/entity/tac_entity.h"
#include "tac-std-lib/meta/tac_meta.h"
#include "tac-std-lib/meta/tac_meta_composite.h"

namespace Tac
{
  // Registers the component type T, and looks it up on entities
  template< typename T >
  struct ComponentRegistration
  {
    // GetPool is a function from World* to the ComponentPool< T >& which owns the components.
    //
    // Fills in everything that can be determined from T and GetPool, the caller provides the rest
    template< auto GetPool >
    static void Register( ComponentInfo info )
    {
      const MetaType* metaType{ &GetMetaType< T >() };
      info.mMetaType = metaType;
      info.mNetVarRegistration.mMetaType = ( const MetaCompositeType* )metaType;
      info.mCreateFn = []( World* world ) -> Component* { return GetPool( world ).Create(); };
      info.mDestroyFn = []( World* world, Component* component )
      {
        GetPool( world ).Destroy( ( T* )component );
      };
      *( sInfo = ComponentInfo::Register() ) = info;
    }

    static auto GetInfo() -> const ComponentInfo*         { return sInfo; }
    static auto Get( const Entity* entity ) -> const T*   { return ( const T* )entity->GetComponent( sInfo ); }
    static auto Get( dynmc Entity* entity ) -> dynmc T*   { return ( dynmc T* )entity->GetComponent( sInfo ); }

  private:
    inline static ComponentInfo* sInfo {};
  };
} // namespace Tac
