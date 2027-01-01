#pragma once

#include "tac-ecs/component/tac_component_pool.h"
#include "tac-ecs/system/tac_system.h"
#include "tac-ecs/tac_space.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h"

namespace Tac
{
  struct Graphics : public System
  {
    void Update() override;
    void DebugImgui() override;

    static void SpaceInitGraphics();
    static auto From( dynmc World* ) -> dynmc Graphics*;
    static auto From( const World* ) -> const Graphics*;
    static void GraphicsDebugImgui( System* );

    ComponentPool< Model >           mModels;
    ComponentPool< Skybox >          mSkyboxes;
    ComponentPool< Light >           mLights;
    ComponentPool< Material >        mMaterials;
    ComponentPool< CameraComponent > mCameras;
    ComponentPool< Sprite3D >        mSprite3Ds;
  };

} // namespace Tac

