#pragma once

#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/containers/tac_vector.h"
#include "tac-std-lib/containers/tac_array.h"
#include "tac-std-lib/containers/tac_map.h"
#include "tac-std-lib/math/tac_vector3.h"
#include "tac-std-lib/math/tac_matrix4.h"
#include "tac-std-lib/dataprocess/tac_hash.h"
#include "tac-std-lib/math/tac_vector2.h"
#include "tac-std-lib/math/tac_vector3.h"
#include "tac-std-lib/math/tac_vector4.h"
#include "tac-std-lib/memory/tac_smart_ptr.h"
#include "tac-rhi/render3/tac_render_api.h"
#include "tac-engine-core/assetmanagers/tac_gpu_input_layout.h"

namespace tinybvh::impl { class BVH; }

namespace Tac
{
  struct MeshRaycast
  {
    struct Result
    {
      bool IsValid() const;
      float mT      {};
      float mU      {};
      float mV      {};
      int   mTriIdx {};
    };
  };

  struct CPUSubMesh
  {
    String mName        {};
    int    mFirstVertex {};
    int    mVertexCount {};
    int    mFirstIndex  {};
    int    mIndexCount  {};
  };

  // Modelspace, mBVH points into mPositions/mIndexes
  struct CPUMesh
  {
    using IndexType = u32;

    CPUMesh();
    CPUMesh( CPUMesh&& ) noexcept;
    ~CPUMesh();

    void BuildBVH();

    auto GetTriangleCount() const -> int;
    auto GetTriangle( int iTri ) const -> Triangle;
    auto Raycast_modelspace( const Ray& ray_modelspace ) const -> MeshRaycast::Result;
    auto Raycast_worldspace( const Ray& ray_worldspace, const m4& model_to_world ) const -> MeshRaycast::Result;

    // Attributes that this mesh doesn't have are set to 0
    auto PackVertices( const CPUSubMesh&, const Render::VertexDeclarations& ) const -> Vector< char >;

    // Relative to the submesh's first vertex
    auto PackIndexes( const CPUSubMesh& ) const -> Vector< IndexType >;

    auto operator = ( CPUMesh&& ) noexcept -> CPUMesh&;

    static const Render::PrimitiveTopology sTopology{ Render::PrimitiveTopology::TriangleList };

    Vector< v4 >                    mPositions; // (x, y, z, 1)
    Vector< v2 >                    mTexCoords;
    Vector< v3 >                    mNormals;
    Vector< v3 >                    mTangents;
    Vector< v3 >                    mBitangents;
    Vector< v4 >                    mColors;
    Vector< IndexType >             mIndexes;
    Vector< CPUSubMesh >            mSubMeshes;
    UniquePtr< tinybvh::impl::BVH > mBVH;
  };

  struct GPUSubMesh
  {
    Render::PrimitiveTopology       mPrimitiveTopology   {};
    Render::BufferHandle            mVertexBuffer        {};
    Render::BufferHandle            mIndexBuffer         {};
    Render::IBindlessArray::Binding mVertexBufferBinding {};
    int                             mIndexCount          {};
    int                             mVertexCount         {};
    String                          mName                {};
  };

  struct GPUMesh
  {
    void ClearBuffers();

    Vector< GPUSubMesh >            mSubMeshes             {};
    Render::VertexDeclarations      mVertexDecls           {};
    Render::BufferHandle            mGPUInputLayoutBuffer  {};
    Render::IBindlessArray::Binding mGPUInputLayoutBinding {};
  };

  struct Mesh
  {
    Mesh() = default;
    explicit Mesh( CPUMesh&& );

    auto GetCPUMesh() const -> const CPUMesh* { return &mCPUMesh; }

    // Returns a GPUMesh contining lazy-init gpu bufs of the given vtx decl.
    // If non are provided, uses all available mesh attributes
    auto GetGPUMesh( Render::VertexDeclarations, Errors& ) -> const GPUMesh*;

    void ClearBuffers();

  private:
    auto CreateGPUMesh( const Render::VertexDeclarations&, Errors& ) const -> GPUMesh;

    using GPUMeshes = FixedVector< GPUMesh, 8 >;

    CPUMesh   mCPUMesh;
    GPUMeshes mGPUMeshes; // 1 GPUMesh per vtx decl
  };

} // namespace Tac
