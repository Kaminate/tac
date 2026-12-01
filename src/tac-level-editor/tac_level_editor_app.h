#pragma once

#include "tac-desktop-app/desktop_app/tac_iapp.h"
#include "tac-ecs/world/tac_world.h"
#include "tac-engine-core/graphics/camera/tac_camera.h"
#include "tac-engine-core/graphics/debug/tac_debug_3d.h"
#include "tac-std-lib/containers/tac_optional.h"

namespace Tac
{
  struct CreationAppState : public App::IState
  {
    CreationAppState() { mWorld.mDebug3DDrawData = &mDebug3DDrawData; }

    Debug3DDrawData  mDebug3DDrawData {};
    World            mWorld           {};
    Optional<Camera> mCamera          {};
  };

  struct LevelEditorApp : public App
  {
    LevelEditorApp( const Config& );

    void Init( Errors& ) override;
    auto GameState_Create() -> State override;
    void GameState_Update( IState* ) override;
    void Update( Errors& ) override;
    void Render( App::RenderParams, Errors& ) override;
    void Uninit( Errors& ) override;
  };

} // namespace Tac

