#include "tac-ecs/physics/collider/tac_collider.h"
#include "tac-ecs/entity/tac_entity.h"
#include "tac-ecs/physics/tac_physics.h"
#include "tac-ecs/component/tac_component_registry.h"
#include "tac-std-lib/math/tac_math_meta.h"
#include "tac-std-lib/meta/tac_meta_composite.h"
#include "tac-std-lib/meta/tac_meta_enum.h"
#include "tac-engine-core/graphics/ui/imgui/tac_imgui.h"

namespace Tac
{
  static ComponentInfo* sEntry;

  TAC_META_REGISTER_ENUM_BEGIN( Collider::Type );
  TAC_META_REGISTER_ENUM_VALUE( kSphere );
  TAC_META_REGISTER_ENUM_VALUE( kCapsule );
  TAC_META_REGISTER_ENUM_VALUE( kRectanglarPrism );
  TAC_META_REGISTER_ENUM_END( Collider::Type );

  TAC_META_REGISTER_COMPOSITE_BEGIN( Collider::SphereData );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mRadius );
  TAC_META_REGISTER_COMPOSITE_END( Collider::SphereData );

  TAC_META_REGISTER_COMPOSITE_BEGIN( Collider::CapsuleData );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mRadius );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mTotalHeight );
  TAC_META_REGISTER_COMPOSITE_END( Collider::CapsuleData );

  TAC_META_REGISTER_COMPOSITE_BEGIN( Collider::RectangularPrismData );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mHalfX );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mHalfY );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mHalfZ );
  TAC_META_REGISTER_COMPOSITE_END( Collider::RectangularPrismData );

  TAC_META_REGISTER_COMPOSITE_BEGIN( Collider );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mType );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mSphereData );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mCapsuleData );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mRectangularPrismData );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mVelocity );
  TAC_META_REGISTER_COMPOSITE_END( Collider );

  auto Collider::GetCollider( Entity* entity ) -> Collider*
  {
    return ( Collider* )entity->GetComponent( sEntry );
  }

  auto Collider::GetEntry() const -> const ComponentInfo* { return sEntry; }

  auto Collider::CreateCollider( World* world ) -> Collider*
  {
    return Physics::GetSystem( world )->mColliders.Create();
  }

  static void DestroyColliderComponent( World* world, Component* component )
  {
    Physics::GetSystem( world )->mColliders.Destroy( ( Collider* )component );
  }

  static auto CreateColliderComponent( World* world ) -> Component*
  {
     return Collider::CreateCollider( world );
  }

  static void DebugComponent(  Component* component  )
  {
    Collider* collider{ ( Collider* )component  };
    ImGuiDragFloat3( "Velocity" , collider->mVelocity.data() );
#if 0
    ImGuiDragFloat( "Capsule Radius", &collider->mRadius  );
    ImGuiDragFloat( "Capsule Height", &collider->mTotalHeight );
#endif
  }

  void Collider::RegisterComponent()
  {
#if 0
    NetVars networkBits;
    networkBits.Add( { "mVelocity",    ( int )TAC_OFFSET_OF( Collider, mVelocity ),    sizeof( float ), 3 } );
    networkBits.Add( { "mRadius",      ( int )TAC_OFFSET_OF( Collider, mRadius ),      sizeof( float ), 1 } );
    networkBits.Add( { "mTotalHeight", ( int )TAC_OFFSET_OF( Collider, mTotalHeight ), sizeof( float ), 1 } );
#endif
    *( sEntry = ComponentInfo::Register() ) = ComponentInfo
    {
      .mName         { "Collider" },
      //sEntry->mNetVars = networkBits;
      .mCreateFn     { CreateColliderComponent },
      .mDestroyFn    { DestroyColliderComponent },
      .mDebugImguiFn { DebugComponent },
      .mMetaType     { &GetMetaType<Collider>() },
    };
  }

}

