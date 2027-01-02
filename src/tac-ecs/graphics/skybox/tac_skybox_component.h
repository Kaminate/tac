#pragma once

#include "tac-ecs/component/tac_component.h"
#include "tac-std-lib/meta/tac_meta_decl.h"
#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h"

namespace Tac
{
  struct Skybox : public Component
  {
    static void RegisterComponent();
    static auto GetInfo() -> const ComponentInfo*;
    auto GetEntry() const -> const ComponentInfo* override { return GetInfo(); }
    String mSkyboxDir;
  };

  TAC_META_DECL( Skybox );
}

