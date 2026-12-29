#pragma once

#include "tac-std-lib/math/tac_matrix4.h"
#include "tac-std-lib/math/tac_vector3.h"
#include "tac-std-lib/math/tac_vector4.h"
#include "tac-std-lib/math/tac_math.h"
#include "tac-std-lib/memory/tac_smart_ptr.h"

namespace Tac { struct Mesh; }

namespace Tac
{
  struct SceneIntersection
  {
    bool IsValid() const { return mInstanceIndex >= 0; }

    float mDistance      {}; // worldspace
    int   mInstanceIndex { -1 }; // in the order of the SceneBVH::AddInstance calls, minus skipped ones
    int   mTriangleIndex { -1 };
    float mU             {}; // weight of the triangle's 2nd vertex
    float mV             {}; // weight of the triangle's 3rd vertex
  };

  // The interpolated vertex data at a SceneIntersection
  struct SceneSurface
  {
    v3 mPosition_worldspace   {};
    v3 mUnitNormal_worldspace {};
    v4 mColor                 {};
  };

  struct SceneBVH
  {
    struct AABB { v3 mMini{}; v3 mMaxi{}; };
    SceneBVH();
    SceneBVH( const SceneBVH& ) = delete;
    ~SceneBVH();

    // Add an instance for every place that a mesh appears, then Build once, before using the
    // functions below.
    // Builds a BVH for each unique Mesh, which points to the Mesh's positions and indexes, so the Mesh
    // can't be moved, changed, or freed before the SceneBVH.
    void AddInstance( const Mesh*, const m4& worldTransform, const v4& color ); // skips empty meshes
    void Build();

    auto Intersect( const Ray& worldspace ) const -> SceneIntersection;
    auto GetSurface( const SceneIntersection& ) const -> SceneSurface;
    auto GetBounds() const -> AABB; // worldspace
    auto GetInstanceCount() const -> int;
    auto GetInstanceBounds( int iInstance ) const -> AABB; // worldspace

  private:
    struct Impl;
    UniquePtr< Impl > mImpl;
  };

} // namespace Tac
