#pragma once

#include "tac-ecs/component/tac_component_pool.h"
#include "tac-ecs/component/tac_component_registry.h"
#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/meta/tac_meta.h"
#include "tac-std-lib/meta/tac_meta_composite.h"

namespace Tac
{
  template< typename T >
  struct RegisterComponentParams
  {
    using GetPoolFn = ComponentPool< T >& (*)( World* );

    const char*                          mName         {};
    GetPoolFn                            mGetPool      {}; // Where the components live
    ComponentInfo::ComponentDebugImguiFn mDebugImguiFn {}; // Optional
    NetMembers                           mNetMembers   {}; // Optional, which members are networked
  };

  template< typename T >
  auto RegisterComponent( RegisterComponentParams< T > params ) -> const ComponentInfo*
  {
    TAC_ASSERT( params.mGetPool );
    static const auto sGetPool{ params.mGetPool };

    const MetaType* metaType{ &GetMetaType< T >() };

    ComponentInfo* info{ ComponentInfo::Register() };
    *info = ComponentInfo
    {
      .mName               { params.mName },
      .mCreateFn           { []( World* world ) -> Component* { return sGetPool( world ).Create(); } },
      .mDestroyFn          { []( World* world, Component* c ) { sGetPool( world ).Destroy( ( T* )c ); } },
      .mDebugImguiFn       { params.mDebugImguiFn },
      .mNetVarRegistration
      {
        .mNetMembers { params.mNetMembers },
        .mMetaType   { ( const MetaCompositeType* )metaType },
      },
      .mMetaType           { metaType },
    };
    return info;
  }
} // namespace Tac
