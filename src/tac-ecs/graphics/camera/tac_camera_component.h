#pragma once

#include "tac-ecs/component/tac_component.h"
#include "tac-engine-core/graphics/camera/tac_camera.h"
#include "tac-std-lib/meta/tac_meta_decl.h"

namespace Tac
{
  struct CameraComponent : public Component
  {
    static void RegisterComponent();
    static auto GetInfo() -> const ComponentInfo*;
    auto GetEntry() const -> const ComponentInfo* override { return GetInfo(); }
    Camera mCamera;
  };

  TAC_META_DECL( CameraComponent );
}

