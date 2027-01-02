#pragma once

#include "tac-ecs/component/tac_component.h"
#include "tac-std-lib/meta/tac_meta_decl.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h"
#include "tac-engine-core/asset/tac_asset.h"

namespace Tac
{
  struct Sprite3D : public Component
  {
    static void RegisterComponent();
    static auto GetInfo() -> const ComponentInfo*;
    auto GetEntry() const -> const ComponentInfo* override { return GetInfo(); }

    AssetPathString mTexturePath  {};
  };


  TAC_META_DECL( Sprite3D );
}

