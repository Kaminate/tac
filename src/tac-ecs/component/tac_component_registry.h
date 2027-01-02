#pragma once

#include "tac-std-lib/dataprocess/tac_serialization.h" // NetVars
#include "tac-ecs/tac_space.h"

namespace Tac
{
  struct ComponentInfo
  {
    using  ComponentCreateFn       = Component* (*) ( World* );
    using  ComponentDestroyFn      = void       (*) ( World*, Component* );
    using  ComponentDebugImguiFn   = void       (*) ( Component* );

    struct Iterate
    {
      auto begin() -> ComponentInfo*;
      auto end() -> ComponentInfo*;
    };

    static auto Register() -> ComponentInfo*;
    static auto Find( const char* ) -> ComponentInfo*;

    auto GetIndex() const -> int;

    //                      Used for debugging network bits and - prefab serialization
    const char*             mName               {};

    //                      Used to create components at runtime
    //                      ( from prefabs, or hardcode, or in editor, or whenever )
    ComponentCreateFn       mCreateFn           {};
    ComponentDestroyFn      mDestroyFn          {};
    ComponentDebugImguiFn   mDebugImguiFn       {};
    NetVarRegistration      mNetVarRegistration {};
    const MetaType*         mMetaType           {};
  };

} // namespace Tac

