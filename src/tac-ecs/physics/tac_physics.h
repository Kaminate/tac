#pragma once

#include "tac-std-lib/math/tac_vector3.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h"

#include "tac-ecs/component/tac_component_pool.h"
#include "tac-ecs/system/tac_system.h"
#include "tac-ecs/tac_space.h"

namespace Tac
{
  struct Physics : public System
  {
    Physics();

    void Integrate();
    void Narrowphase();
    void DebugDrawCapsules();
    void DebugDrawTerrains();

    // ---------------------------------------------------------------------------------------------

    void Update() override;
    void DebugImgui() override;

    // ---------------------------------------------------------------------------------------------

    static void SpaceInitPhysics();
    static auto GetSystem( dynmc World* ) -> dynmc Physics*;
    static auto GetSystem( const World* ) -> const Physics*;

    // ---------------------------------------------------------------------------------------------

    ComponentPool< Collider > mColliders;
    ComponentPool< Terrain >  mTerrains;

    bool      mDebugDrawCollision       { true };
    float     mGravity                  { -9.8f };
    bool      mGravityOn                { true };
    v3        mDebugDrawCapsuleColor    { v3( 19, 122, 152 ) / 255.0f };
    bool      mShouldDebugDrawCapsules  { true };
    bool      mRunning                  { true };
    v3        mDebugDrawTerrainColor    { v3( 122, 19, 152 ) / 255.0f };
    bool      mShouldDebugDrawTerrains  { true };
    bool      mShouldIntegrate          { true };
    bool      mShouldNarrowphase        { true };
    bool      mGJKDebugging             { true };
    int       mGJKDebugMaxIter          { 10 };
    int       mGJKDebugMaxEPAIter       { 10 };
  };

} // namespace Tac

