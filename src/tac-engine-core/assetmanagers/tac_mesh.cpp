#include "tac-engine-core/assetmanagers/tac_mesh.h"
#include "tac-engine-core/thirdparty/tiny_bvh/tac_tiny_bvh.h"
#include "tac-std-lib/math/tac_vector4.h"

namespace Tac
{


  // -----------------------------------------------------------------------------------------------

  bool MeshRaycast::Result::IsValid() const { return mT > 0; }

  // -----------------------------------------------------------------------------------------------

  static auto ConvertWorldToModelRay( const Ray& ray_worldspace, const m4& model_to_world ) -> Ray
  {
    bool invExists{};
    const m4 world_to_model{ m4::Inverse( model_to_world, &invExists ) };
    TAC_ASSERT( invExists );
    return Ray{
        .mOrigin    { ( world_to_model * v4( ray_worldspace.mOrigin, 1 ) ).xyz() },
        .mDirection { ( world_to_model * v4( ray_worldspace.mDirection, 0 ) ).xyz() },
    };
  }

  CPUMesh::CPUMesh() = default;
  CPUMesh::CPUMesh( CPUMesh&& ) noexcept = default;
  CPUMesh::~CPUMesh() = default;
  auto CPUMesh::operator = ( CPUMesh&& ) noexcept -> CPUMesh& = default;

  void CPUMesh::BuildBVH()
  {
    mBVH.clear();
    if( !GetTriangleCount() ) // tinybvh can't build an empty BVH
      return;

    for( const IndexType index : mIndexes )
      TAC_ASSERT_INDEX( index, mPositions.size() );

    static_assert( sizeof( *mPositions.data() ) == sizeof( tinybvh::bvhvec4 ) );
    mBVH = TAC_NEW tinybvh::BVH;
    mBVH->Build( ( const tinybvh::bvhvec4* )mPositions.data(),
                 mIndexes.data(),
                 ( u32 )GetTriangleCount() );
  }

  auto CPUMesh::GetTriangleCount() const -> int { return mIndexes.size() / 3; }

  auto CPUMesh::GetTriangle( const int iTri ) const -> Triangle
  {
    return Triangle
    {
      .mVertices
      {
        mPositions[ ( int )mIndexes[ iTri * 3 + 0 ] ].xyz(),
        mPositions[ ( int )mIndexes[ iTri * 3 + 1 ] ].xyz(),
        mPositions[ ( int )mIndexes[ iTri * 3 + 2 ] ].xyz(),
      },
    };
  }

  auto CPUMesh::Raycast_modelspace( const Ray& ray_modelspace ) const -> MeshRaycast::Result
  {
    if( !GetTriangleCount() )
      return {};

    TAC_ASSERT_MSG( mBVH, "Call BuildBVH first" );

    const v3& o{ ray_modelspace.mOrigin };
    const v3& d{ ray_modelspace.mDirection };
    tinybvh::Ray ray( { o.x, o.y, o.z }, { d.x, d.y, d.z } );
    mBVH->Intersect( ray );
    if( ray.hit.t >= BVH_FAR )
      return {};

    return MeshRaycast::Result
    {
      .mT      { ray.hit.t },
      .mU      { ray.hit.u },
      .mV      { ray.hit.v },
      .mTriIdx { ( int )ray.hit.prim },
    };
  }

  auto CPUMesh::Raycast_worldspace( const Ray& ray_worldspace, const m4& model_to_world ) const -> MeshRaycast::Result
  {
    const Ray ray_modelspace{ ConvertWorldToModelRay( ray_worldspace, model_to_world ) };
    const MeshRaycast::Result result_modelspace{ Raycast_modelspace( ray_modelspace ) };
    if( !result_modelspace.IsValid() )
      return {};
    const v3 hitPoint_modelspace{ray_modelspace.mOrigin + result_modelspace.mT * ray_modelspace.mDirection };
    const v3 hitPoint_worldspace{ ( model_to_world * v4( hitPoint_modelspace, 1 ) ).xyz() };
    dynmc MeshRaycast::Result result_worldspace{ result_modelspace };
    result_worldspace.mT = Dot( hitPoint_worldspace - ray_worldspace.mOrigin, ray_worldspace.mDirection )
      / ray_worldspace.mDirection.Length();
    return result_worldspace;
  }

  // -----------------------------------------------------------------------------------------------

  void GPUSubMesh::ClearBuffers()
  {
    Render::IDevice* renderDevice{ Render::RenderApi::GetRenderDevice() };
    renderDevice->DestroyBuffer( mIndexBuffer );
    renderDevice->DestroyBuffer( mVertexBuffer );
    mIndexBuffer = {};
    mVertexBuffer = {};
  }

  void GPUMesh::ClearBuffers()
  {
    for( GPUSubMesh& subMesh : mSubMeshes )
      subMesh.ClearBuffers();

    Render::IDevice* renderDevice{ Render::RenderApi::GetRenderDevice() };
    renderDevice->DestroyBuffer( mGPUInputLayoutBuffer );
    mGPUInputLayoutBuffer = {};
  }

  // -----------------------------------------------------------------------------------------------


} // namespace Tac
