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

  // Modelspace, mBVH points into mPositions/mIndexes
  struct CPUMesh
  {
    CPUMesh();
    CPUMesh( CPUMesh&& ) noexcept;
    ~CPUMesh();
    auto operator = ( CPUMesh&& ) noexcept -> CPUMesh&;

    void BuildBVH();

    auto GetTriangleCount() const -> int;
    auto GetTriangle( int iTri ) const -> Triangle; // modelspace
    auto Raycast_modelspace( const Ray& ray_modelspace ) const -> MeshRaycast::Result;
    auto Raycast_worldspace( const Ray& ray_worldspace, const m4& model_to_world ) const -> MeshRaycast::Result;

    // Topology assumed to be triangle list
    using IndexType = u32;
    Vector< v4 >        mPositions; // w is 1
    Vector< v2 >        mTexCoords;
    Vector< v3 >        mNormals;
    Vector< v3 >        mTangents;
    Vector< v3 >        mBitangents;
    Vector< IndexType > mIndexes;

    UniquePtr< tinybvh::impl::BVH > mBVH;
  };

  struct GPUSubMesh
  {
    void                            ClearBuffers();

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
    Vector< GPUSubMesh >            mSubMeshes             {};
    Render::VertexDeclarations      mVertexDecls           {};
    Render::BufferHandle            mGPUInputLayoutBuffer  {};
    Render::IBindlessArray::Binding mGPUInputLayoutBinding {};
  };

  struct Mesh
  {
    GPUMesh mGPUMesh{};
    CPUMesh mCPUMesh{};
  };

} // namespace Tac
