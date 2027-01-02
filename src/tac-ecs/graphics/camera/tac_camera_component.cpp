#include "tac_camera_component.h" // self-inc

#include "tac-ecs/component/tac_component_registration.h"
#include "tac-ecs/entity/tac_entity.h"
#include "tac-ecs/graphics/tac_graphics.h"

namespace Tac
{
  static const ComponentInfo* sComponentInfo;

  TAC_META_REGISTER_COMPOSITE_BEGIN( CameraComponent );
  TAC_META_REGISTER_COMPOSITE_END( CameraComponent );

  static void CameraComponentDebugImgui( Component* component )
  {
    auto camera{ ( CameraComponent* )component };
    TAC_UNUSED_PARAMETER( camera );
  }


  // -----------------------------------------------------------------------------------------------

  auto CameraComponent::GetInfo() -> const ComponentInfo* { return sComponentInfo; }

  void CameraComponent::RegisterComponent()
  {
    sComponentInfo = Tac::RegisterComponent< CameraComponent >(
      {
        .mName         { "CameraComponent" },
        .mGetPool      { []( World* world ) -> auto& { return Graphics::From( world )->mCameras; } },
        .mDebugImguiFn { CameraComponentDebugImgui },
        .mNetMembers   { NetMembers::AllSet() },
      } );
  }

} // namespace Tac

