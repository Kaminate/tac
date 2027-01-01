#include "tac_camera_component.h" // self-inc

#include "tac-ecs/component/tac_component_registration.h"
#include "tac-ecs/entity/tac_entity.h"
#include "tac-ecs/graphics/tac_graphics.h"

namespace Tac
{
  TAC_META_REGISTER_COMPOSITE_BEGIN( CameraComponent );
  TAC_META_REGISTER_COMPOSITE_END( CameraComponent );

  static void CameraComponentDebugImgui( Component* component )
  {
    auto camera{ ( CameraComponent* )component };
    TAC_UNUSED_PARAMETER( camera );
  }


  // -----------------------------------------------------------------------------------------------

  auto CameraComponent::GetCamera( const Entity* entity ) -> const CameraComponent* { return ComponentRegistration< CameraComponent >::Get( entity ); }

  auto CameraComponent::GetCamera( dynmc Entity* entity ) -> dynmc CameraComponent* { return ComponentRegistration< CameraComponent >::Get( entity ); }

  auto CameraComponent::GetEntry() const -> const ComponentInfo* { return ComponentRegistration< CameraComponent >::GetInfo(); }

  void CameraComponent::RegisterComponent()
  {
    ComponentRegistration< CameraComponent >::Register<
      []( World* world ) -> auto& { return Graphics::From( world )->mCameras; } >(
      {
        .mName               { "CameraComponent" },
        .mDebugImguiFn       { CameraComponentDebugImgui },
        .mNetVarRegistration { .mNetMembers { NetMembers::AllSet() } },
      } );
  }

} // namespace Tac

