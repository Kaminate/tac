#include "tac-engine-core/assetmanagers/tac_mesh.h"
#include "tac-engine-core/assetmanagers/tac_model_asset_manager.h"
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

  struct CPUVertexAttribute
  {
    const void*                   mData   {};
    Render::VertexAttributeFormat mFormat {};
  };

  template< typename T >
  static auto GetVertexAttributeFormat() -> Render::VertexAttributeFormat
  {
    if constexpr( is_same< T, v2 >::value ) { return Render::VertexAttributeFormat::GetVector2(); }
    else if constexpr( is_same< T, v3 >::value ) { return Render::VertexAttributeFormat::GetVector3(); }
    else if constexpr( is_same< T, v4 >::value ) { return Render::VertexAttributeFormat::GetVector4(); }
    else static_assert( false, "Unsupported vertex attribute type" );
  }

  template< typename T >
  static auto MakeCPUVertexAttribute( const Vector< T >& ts ) -> CPUVertexAttribute
  {
    if( ts.empty() )
      return {};

    return CPUVertexAttribute
    {
      .mData   { ts.data() },
      .mFormat { GetVertexAttributeFormat< T >() },
    };
  }

  static auto GetCPUVertexAttribute( const CPUMesh& cpuMesh,
                                     const Render::Attribute attribute ) -> CPUVertexAttribute
  {
    switch( attribute )
    {
      case Render::Attribute::Position:   return MakeCPUVertexAttribute( cpuMesh.mPositions );
      case Render::Attribute::Texcoord:   return MakeCPUVertexAttribute( cpuMesh.mTexCoords );
      case Render::Attribute::Normal:     return MakeCPUVertexAttribute( cpuMesh.mNormals );
      case Render::Attribute::Tangent:    return MakeCPUVertexAttribute( cpuMesh.mTangents );
      case Render::Attribute::Color:      return MakeCPUVertexAttribute( cpuMesh.mColors );
      case Render::Attribute::BoneIndex:  return {}; // not yet supported
      case Render::Attribute::BoneWeight: return {}; // not yet supported
      case Render::Attribute::Coeffs:     return {}; // not yet supported
      default: TAC_ASSERT_INVALID_CASE( attribute ); return {};
    }
  }

  static auto GetAvailableVtxDecls( const CPUMesh& cpuMesh ) -> Render::VertexDeclarations
  {
    Render::VertexDeclarations vtxDecls;
    int runningStride{};

    for( Render::Attribute attribute{ Render::Attribute::First };
         ( int )attribute <= ( int )Render::Attribute::Last;
         attribute = ( Render::Attribute )( ( int )attribute + 1 ) )
    {
      const CPUVertexAttribute src{ GetCPUVertexAttribute( cpuMesh, attribute ) };
      if( !src.mData )
        continue;

      const Render::VertexDeclaration vtxDecl
      {
        .mAttribute         { attribute },
        .mFormat            { src.mFormat },
        .mAlignedByteOffset { runningStride },
      };
      vtxDecls.push_back( vtxDecl );
      runningStride += vtxDecl.mFormat.CalculateTotalByteCount();
    }
    return vtxDecls;
  }

  auto CPUMesh::PackVertices( const CPUSubMesh& subMesh,
                              const Render::VertexDeclarations& vtxDecls ) const -> Vector< char >
  {
    const int dstStride{ vtxDecls.CalculateStride() };
    Vector< char > dstBytes( subMesh.mVertexCount * dstStride, ( char )0 );
    for( const Render::VertexDeclaration& vtxDecl : vtxDecls )
    {
      const CPUVertexAttribute src{ GetCPUVertexAttribute( *this, vtxDecl.mAttribute ) };
      if( !src.mData )
        continue;

      const Render::VertexAttributeFormat& dstFormat{ vtxDecl.mFormat };
      TAC_ASSERT_MSG( dstFormat.mPerElementDataType == src.mFormat.mPerElementDataType &&
                      dstFormat.mPerElementByteCount == src.mFormat.mPerElementByteCount,
                      "Converting between number types isn't supported" );

      const int srcByteCount{ src.mFormat.CalculateTotalByteCount() };
      const int copyByteCount{ Min( srcByteCount, dstFormat.CalculateTotalByteCount() ) };
      for( int iVtx{}; iVtx < subMesh.mVertexCount; ++iVtx )
        MemCpy( dstBytes.data() + iVtx * dstStride + vtxDecl.mAlignedByteOffset,
                ( const char* )src.mData + ( subMesh.mFirstVertex + iVtx ) * srcByteCount,
                copyByteCount );
    }
    return dstBytes;
  }

  auto CPUMesh::PackIndexes( const CPUSubMesh& subMesh ) const -> Vector< IndexType >
  {
    Vector< IndexType > indexes( subMesh.mIndexCount );
    for( int i{}; i < subMesh.mIndexCount; ++i )
      indexes[ i ] = mIndexes[ subMesh.mFirstIndex + i ] - ( IndexType )subMesh.mFirstVertex;
    return indexes;
  }

  // -----------------------------------------------------------------------------------------------

  void GPUMesh::ClearBuffers()
  {
    Render::IDevice* renderDevice{ Render::RenderApi::GetRenderDevice() };
    for( GPUSubMesh& subMesh : mSubMeshes )
    {
      renderDevice->DestroyBuffer( subMesh.mVertexBuffer );
      renderDevice->DestroyBuffer( subMesh.mIndexBuffer );
      subMesh.mVertexBuffer = {};
      subMesh.mIndexBuffer = {};
    }

    renderDevice->DestroyBuffer( mGPUInputLayoutBuffer );
    mGPUInputLayoutBuffer = {};
  }

  // -----------------------------------------------------------------------------------------------

  static auto CreateVertexBuffer( const CPUMesh& cpuMesh,
                                  const CPUSubMesh& subMesh,
                                  const Render::VertexDeclarations& vtxDecls,
                                  Errors& errors ) -> Render::BufferHandle
  {
    const Vector< char > bytes{ cpuMesh.PackVertices( subMesh, vtxDecls ) };
    const Render::Binding binding
    {
      Render::Binding::VertexBuffer | // IASetVertexBuffers
      Render::Binding::ShaderResource // bindless
    };
    const Render::CreateBufferParams createBufferParams
    {
      .mByteCount     { bytes.size() },
      .mBytes         { bytes.data() },
      .mStride        { vtxDecls.CalculateStride() },
      .mUsage         { Render::Usage::Static },
      .mBinding       { binding },
      .mGpuBufferMode { Render::GpuBufferMode::kByteAddress },
      .mOptionalName  { subMesh.mName + " vtxs" },
      .mStackFrame    { TAC_STACK_FRAME },
    };
    return Render::RenderApi::GetRenderDevice()->CreateBuffer( createBufferParams, errors );
  }

  static auto CreateIndexBuffer( const CPUMesh& cpuMesh,
                                 const CPUSubMesh& subMesh,
                                 Errors& errors ) -> Render::BufferHandle
  {
    static_assert( sizeof( CPUMesh::IndexType ) == 4 ); // kR32_uint
    const Vector< CPUMesh::IndexType > indexes{ cpuMesh.PackIndexes( subMesh ) };
    const Render::CreateBufferParams createBufferParams
    {
      .mByteCount    { indexes.size() * ( int )sizeof( CPUMesh::IndexType ) },
      .mBytes        { indexes.data() },
      .mUsage        { Render::Usage::Static },
      .mBinding      { Render::Binding::IndexBuffer },
      .mGpuBufferFmt { Render::TexFmt::kR32_uint },
      .mOptionalName { subMesh.mName + " idxs" },
      .mStackFrame   { TAC_STACK_FRAME },
    };
    return Render::RenderApi::GetRenderDevice()->CreateBuffer( createBufferParams, errors );
  }

  static auto CreateInputLayoutBuffer( const Render::VertexDeclarations& vtxDecls,
                                       const StringView name,
                                       Errors& errors ) -> Render::BufferHandle
  {
    const Render::GPUInputLayout gpuInputLayout( vtxDecls );
    const Render::CreateBufferParams createBufferParams
    {
      .mByteCount     { sizeof( Render::GPUInputLayout ) },
      .mBytes         { &gpuInputLayout },
      .mStride        { sizeof( Render::GPUInputLayout ) },
      .mUsage         { Render::Usage::Static },
      .mBinding       { Render::Binding::ShaderResource },
      .mGpuBufferMode { Render::GpuBufferMode::kByteAddress },
      .mOptionalName  { name },
      .mStackFrame    { TAC_STACK_FRAME },
    };
    return Render::RenderApi::GetRenderDevice()->CreateBuffer( createBufferParams, errors );
  }

  Mesh::Mesh( CPUMesh&& cpuMesh ) : mCPUMesh( Tac::move( cpuMesh ) )
  {
    mCPUMesh.BuildBVH();
  }

  auto Mesh::CreateGPUMesh( const Render::VertexDeclarations& vtxDecls, Errors& errors ) const -> GPUMesh
  {
    Render::IBindlessArray* bindlessArray{ ModelAssetManager::GetBindlessArray() };

    GPUMesh gpuMesh{ .mVertexDecls{ vtxDecls } };
    for( const CPUSubMesh& cpuSubMesh : mCPUMesh.mSubMeshes )
    {
      TAC_DECL_RET( const Render::BufferHandle vertexBuffer{
        CreateVertexBuffer( mCPUMesh, cpuSubMesh, vtxDecls, errors ) } );
      TAC_DECL_RET( const Render::BufferHandle indexBuffer{
        CreateIndexBuffer( mCPUMesh, cpuSubMesh, errors ) } );
      TAC_DECL_RET( const Render::IBindlessArray::Binding vertexBufferBinding{
        bindlessArray->Bind( vertexBuffer, errors ) } );
      gpuMesh.mSubMeshes.push_back(
        GPUSubMesh
        {
          .mPrimitiveTopology   { Render::PrimitiveTopology::TriangleList },
          .mVertexBuffer        { vertexBuffer },
          .mIndexBuffer         { indexBuffer },
          .mVertexBufferBinding { vertexBufferBinding },
          .mIndexCount          { cpuSubMesh.mIndexCount },
          .mVertexCount         { cpuSubMesh.mVertexCount },
          .mName                { cpuSubMesh.mName },
        } );
    }

    const String inputLayoutName{ mCPUMesh.mSubMeshes[ 0 ].mName + " input layout" };
    TAC_CALL_RET( gpuMesh.mGPUInputLayoutBuffer =
      CreateInputLayoutBuffer( vtxDecls, inputLayoutName, errors ) );
    TAC_CALL_RET( gpuMesh.mGPUInputLayoutBinding =
      bindlessArray->Bind( gpuMesh.mGPUInputLayoutBuffer, errors ) );
    return gpuMesh;
  }

  auto Mesh::GetGPUMesh( Render::VertexDeclarations vtxDecls, Errors& errors ) -> const GPUMesh*
  {
    if( vtxDecls.empty() )
      vtxDecls = GetAvailableVtxDecls( mCPUMesh );

    for( const GPUMesh& gpuMesh : mGPUMeshes )
      if( gpuMesh.mVertexDecls == vtxDecls )
        return &gpuMesh;

    TAC_RAISE_ERROR_IF_RETURN( mCPUMesh.mSubMeshes.empty(), "The mesh has nothing to draw" );
    TAC_RAISE_ERROR_IF_RETURN( mGPUMeshes.size() == mGPUMeshes.max_size(), "The mesh has too many vertex formats" );
    TAC_DECL_RET( const GPUMesh gpuMesh{ CreateGPUMesh( vtxDecls, errors ) } );
    mGPUMeshes.push_back( gpuMesh );
    return &mGPUMeshes.back();
  }

  void Mesh::ClearBuffers()
  {
    for( GPUMesh& gpuMesh : mGPUMeshes )
      gpuMesh.ClearBuffers();
    mGPUMeshes.clear();
  }

  // -----------------------------------------------------------------------------------------------

} // namespace Tac
