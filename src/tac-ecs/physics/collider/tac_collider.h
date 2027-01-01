#pragma once

#include "tac-std-lib/math/tac_vector3.h"
#include "tac-std-lib/meta/tac_meta_decl.h"
#include "tac-ecs/component/tac_component.h"

namespace Tac
{
  struct Collider : public Component
  {
    enum Type
    {
      kSphere,
      kCapsule,
      kRectanglarPrism,
    };

    struct SphereData           { float mRadius { 0.5f }; };
    struct CapsuleData          { float mRadius { 0.5f }; float mTotalHeight { 2.0f }; };
    struct RectangularPrismData { float mHalfX { 0.5f }; float mHalfY { 0.5f }; float mHalfZ { 0.5f }; };

    static void RegisterComponent();
    static auto CreateCollider( World* ) -> Collider*;
    static auto GetCollider( Entity* ) -> Collider*;
    auto GetEntry() const -> const ComponentInfo* override;

    Type                 mType                 {};
    SphereData           mSphereData           {};
    CapsuleData          mCapsuleData          {};
    RectangularPrismData mRectangularPrismData {};
    v3                   mVelocity             {};
  };
  TAC_META_DECL( Collider );
}

