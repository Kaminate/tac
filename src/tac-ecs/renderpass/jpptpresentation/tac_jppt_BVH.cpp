#include "tac_jppt_BVH.h" // self-inc

#include "tac-engine-core/assetmanagers/tac_mesh.h" // Mesh
#include "tac-engine-core/thirdparty/tiny_bvh/tac_tiny_bvh.h"
#include "tac-std-lib/containers/tac_vector.h"
#include "tac-std-lib/tac_ints.h"

namespace Tac
{
  static_assert( sizeof( m4 ) == sizeof( tinybvh::BLASInstance::transform ) );

  // One appearance of a Mesh in the scene
  struct BVHInstance
  {
    const Mesh* mMesh            {}; // not owned
    m4          mTransform       {};
    m4          mNormalTransform {};
    v4          mColor           {};
  };

  struct SceneBVH::Impl
  {
    // Indexed by SceneIntersection::mInstanceIndex
    Vector< BVHInstance >           mInstances     {};
    Vector< tinybvh::BVHBase* >     mBLASes        {}; // one per instance, owned by the Meshes
    Vector< tinybvh::BLASInstance > mBLASInstances {};

    tinybvh::BVH                    mTLAS          {}; // points to mBLASes and mBLASInstances
  };

  static auto ToTinyBVH( const v3& v ) -> tinybvh::bvhvec3     { return { v.x, v.y, v.z }; }
  static auto FromTinyBVH( const tinybvh::bvhvec3& v ) -> v3   { return { v.x, v.y, v.z }; }

  // -----------------------------------------------------------------------------------------------

  SceneBVH::SceneBVH() : mImpl{ TAC_NEW Impl } {}
  SceneBVH::~SceneBVH() = default;

  void SceneBVH::AddInstance( const Mesh* mesh, const m4& worldTransform, const v4& color )
  {
    if( !mesh->GetCPUMesh()->GetTriangleCount() )
      return;

    TAC_ASSERT( mesh->GetCPUMesh()->mBVH );

    dynmc bool worldTransformInvExists{};
    const m4 worldTransformInv{ m4::Inverse( worldTransform, &worldTransformInvExists ) };
    if( !worldTransformInvExists )
      return;

    mImpl->mInstances.push_back( BVHInstance
      {
        .mMesh            { mesh },
        .mTransform       { worldTransform },
        .mNormalTransform { m4::Transpose( worldTransformInv ) },
        .mColor           { color },
      } );
  }

  void SceneBVH::Build()
  {
    const int nInstances{ mImpl->mInstances.size() };
    if( !nInstances )
      return;

    mImpl->mBLASes.resize( nInstances );
    mImpl->mBLASInstances.resize( nInstances );
    for( int i{}; i < nInstances; ++i )
    {
      const BVHInstance& instance{ mImpl->mInstances[ i ] };
      tinybvh::BLASInstance& blasInstance{ mImpl->mBLASInstances[ i ] };
      blasInstance.blasIdx = ( u32 )i;

      // const_cast< sigh >
      mImpl->mBLASes[ i ] = const_cast< tinybvh::BVH* >( instance.mMesh->GetCPUMesh()->mBVH.Get() );

      // same layout (no transpose needed)
      MemCpy( &blasInstance.transform, &instance.mTransform, sizeof( m4 ) );
    }

    // This also computes the inverse transform and worldspace bounds of each instance
    mImpl->mTLAS.Build( mImpl->mBLASInstances.data(),
                        ( u32 )nInstances,
                        mImpl->mBLASes.data(),
                        ( u32 )mImpl->mBLASes.size() );
  }

  auto SceneBVH::Intersect( const Ray& worldspaceRay ) const -> SceneIntersection
  {
    if( mImpl->mInstances.empty() )
      return {};

    tinybvh::Ray ray(
      ToTinyBVH( worldspaceRay.mOrigin ),
      ToTinyBVH( Normalize( worldspaceRay.mDirection ) ) );
    mImpl->mTLAS.Intersect( ray );
    if( ray.hit.t >= BVH_FAR )
      return {};

    return SceneIntersection
    {
      .mDistance      { ray.hit.t },
      .mInstanceIndex { ( int )ray.hit.inst },
      .mTriangleIndex { ( int )ray.hit.prim },
      .mU             { ray.hit.u },
      .mV             { ray.hit.v },
    };
  }

  auto SceneBVH::GetSurface( const SceneIntersection& intersection ) const -> SceneSurface
  {
    TAC_ASSERT( intersection.IsValid() );
    const BVHInstance& instance{ mImpl->mInstances[ intersection.mInstanceIndex ] };
    const CPUMesh& meshData{ *instance.mMesh->GetCPUMesh() };

    const int i0{ ( int )meshData.mIndexes[ intersection.mTriangleIndex * 3 + 0 ] };
    const int i1{ ( int )meshData.mIndexes[ intersection.mTriangleIndex * 3 + 1 ] };
    const int i2{ ( int )meshData.mIndexes[ intersection.mTriangleIndex * 3 + 2 ] };

    const float u{ intersection.mU };
    const float v{ intersection.mV };
    const float w{ 1 - u - v };

    const v4 p0{ meshData.mPositions[ i0 ] };
    const v4 p1{ meshData.mPositions[ i1 ] };
    const v4 p2{ meshData.mPositions[ i2 ] };
    const v3 e1{ ( p1 - p0 ).xyz() };
    const v3 e2{ ( p2 - p0 ).xyz() };
    const v4 pos_modelspace{ p0 * w + p1 * u + p2 * v };
    const v3 pos_worldspace{ ( instance.mTransform * pos_modelspace ).xyz() };

    const Vector< v3 >& normals{ meshData.mNormals };
    const v4 nor_modelspace{ normals.size() == meshData.mPositions.size()
                             ? normals[ i0 ] * w + normals[ i1 ] * u + normals[ i2 ] * v
                             : Cross( e1, e2 ), 0 };
    const v3 unitNor_worldspace{
      Normalize( ( instance.mNormalTransform * nor_modelspace ).xyz() ) };
    return SceneSurface
    {
      .mPosition_worldspace   { pos_worldspace },
      .mUnitNormal_worldspace { unitNor_worldspace },
      .mColor                 { instance.mColor },
    };
  }

  auto SceneBVH::GetBounds() const -> AABB
  {
    return mImpl->mInstances.empty() ? AABB{} : AABB{
      .mMini = FromTinyBVH( mImpl->mTLAS.aabbMin ),
      .mMaxi = FromTinyBVH( mImpl->mTLAS.aabbMax ),
    };
  }

  auto SceneBVH::GetInstanceCount() const -> int { return mImpl->mInstances.size(); }

  auto SceneBVH::GetInstanceBounds( int iInstance ) const -> AABB
  {
    TAC_ASSERT_INDEX( iInstance, GetInstanceCount() );
    TAC_ASSERT( !mImpl->mBLASInstances.empty() ); // call Build first
    const tinybvh::BLASInstance& blasInstance{ mImpl->mBLASInstances[ iInstance ] };
    return
    {
      .mMini = FromTinyBVH( blasInstance.aabbMin ),
      .mMaxi = FromTinyBVH( blasInstance.aabbMax ),
    };
  }

} // namespace Tac
