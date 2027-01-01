#include "tac_graphics.h" // self-inc

#include "tac-ecs/entity/tac_entity.h"
#include "tac-ecs/graphics/camera/tac_camera_component.h"
#include "tac-ecs/graphics/light/tac_light.h"
#include "tac-ecs/graphics/material/tac_material.h"
#include "tac-ecs/graphics/model/tac_model.h"
#include "tac-ecs/graphics/skybox/tac_skybox_component.h"
#include "tac-ecs/graphics/sprite3d/tac_sprite3d.h"
#include "tac-ecs/renderpass/game/tac_game_presentation.h"
#include "tac-ecs/world/tac_world.h"
#include "tac-engine-core/graphics/ui/imgui/tac_imgui.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h"

namespace Tac
{
  static SystemInfo* sGraphicsInfo;

  static auto CreateGraphicsSystem() -> System* { return TAC_NEW Graphics; }

  void Graphics::Update()
  {
    for( CameraComponent* cameraComponent : mCameras.Iterate( kIterateIncludeInactive ) )
    {
      //dynmc Camera& camera{ cameraComponent->mCamera };
      cameraComponent->mCamera.mPos = cameraComponent->mEntity->mWorldTransform.GetColumn(3).xyz();
      cameraComponent->mCamera.mForwards = cameraComponent->mEntity->mWorldTransform.GetColumn( 2 ).xyz();
      cameraComponent->mCamera.mRight = cameraComponent->mEntity->mWorldTransform.GetColumn( 0 ).xyz();
      cameraComponent->mCamera.mUp = cameraComponent->mEntity->mWorldTransform.GetColumn( 1 ).xyz();
    }
  }

  // Why does Graphics::DebugImgui() and GraphicsDebugImgui() exist
  void Graphics::DebugImgui()
  {
    //if( !ImGui::CollapsingHeader( "Graphics" ) )
    //  return;
    //ImGui::Indent();
    //OnDestruct( ImGui::Unindent() );
    //ImGui::Text( "Debug draw vert count: %i", mDebugDrawVerts.size() );

    ImGuiText( __FUNCTION__ );
    ImGuiText( "Graphics::DebugImgui()" );
  }

  void Graphics::GraphicsDebugImgui( System* system )
  {
    Graphics* graphics { ( Graphics* )system };

  #if TAC_GAME_PRESENTATION_ENABLED()
    // ??????
    GamePresentation::DebugImGui( graphics );
  #endif

  }


  void Graphics::SpaceInitGraphics()
  {
    sGraphicsInfo = SystemInfo::Register();
    sGraphicsInfo->mName = "Graphics";
    sGraphicsInfo->mCreateFn = CreateGraphicsSystem;
    sGraphicsInfo->mDebugImGui = GraphicsDebugImgui;

    Model::RegisterComponent();
    Skybox::RegisterComponent();
    Light::RegisterComponent();
    Material::RegisterComponent();
    CameraComponent::RegisterComponent();
    Sprite3D::RegisterComponent();
  }

  auto Graphics::From( dynmc World* world ) -> dynmc Graphics* { return ( dynmc Graphics* )world->GetSystem( sGraphicsInfo ); }
  auto Graphics::From( const World* world ) -> const Graphics* { return ( const Graphics* )world->GetSystem( sGraphicsInfo ); }

} // namespace Tac

