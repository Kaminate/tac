#pragma once

#include "tac-std-lib/math/tac_vector2i.h"
#include "tac-std-lib/math/tac_vector4.h"
#include "tac-std-lib/error/tac_stack_frame.h"
#include "tac-std-lib/error/tac_error_handling.h"
#include "tac-std-lib/containers/tac_fixed_vector.h"
#include "tac-std-lib/containers/tac_vector.h"
#include "tac-std-lib/containers/tac_span.h"
#include "tac-std-lib/containers/tac_array.h"
#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/tac_ints.h"
#include "tac-std-lib/tac_type_traits.h"
#include "tac-rhi/render3/tac_render_handle.h"
#include "tac-std-lib/filesystem/tac_filesystem.h"

namespace Tac::Render
{
  struct IContext;
  struct IDevice;

  // Used for Textures and Index Buffers and Structured Vertex Buffers
  enum class TexFmt
  {
    kUnknown = 0,
    kD24S8,
    kRGBA16F,
    kR8_unorm,
    kR16_uint,
    kR32_uint,
    kR32_float,
    kRGBA8_unorm,
    kRGBA8_unorm_srgb,
  };

  auto GetTexFmtSize( TexFmt ) -> int;

  // -----------------------------------------------------------------------------------------------

  // vvv can/should this/some of section be deleted?

  enum class BlendMode
  {
    Add,
  };

  enum class BlendConstants
  {
    One,
    Zero,
    SrcRGB,
    SrcA,
    OneMinusSrcA,
  };

  enum class FillMode
  {
    Solid,
    Wireframe
  };

  enum class CullMode
  {
    None,
    Back,
    Front
  };

  enum class AddressMode
  {
    Wrap,
    Clamp,
    Border,
  };

  enum class Comparison
  {
    Always,
    Never,
  };

  enum class Filter
  {
    Point,
    Linear,
    Aniso,
    Count,
  };

  enum class DepthFunc
  {
    Less,
    LessOrEqual,
  };

  // Must mirror the enum in inputlayout.hlsl
  enum class Attribute : u32 // Used to hardcode shader semantics/indexes
  {
    Unknown = 0,
    Position,
    Normal,
    Texcoord,
    Color,
    BoneIndex,
    BoneWeight,
    Tangent,
    Coeffs,
    First = Position,
    Last = Coeffs,
  };

  // Must mirror the enum in inputlayout.hlsl
  enum class GraphicsType
  {
    unknown,
    sint,
    uint,
    snorm,
    unorm,
    real
  };

  struct FormatElement
  {
    static auto GetFloat() -> FormatElement;
    int          mPerElementByteCount {};
    GraphicsType mPerElementDataType  { GraphicsType::unknown };
  };


  // Used so the gpu can translate from cpu types to gpu types
  struct VertexAttributeFormat
  {
    auto CalculateTotalByteCount() const -> int;
    static auto FromElements( FormatElement, int = 1 ) -> VertexAttributeFormat;
    static auto GetFloat() -> VertexAttributeFormat;
    static auto GetVector2() -> VertexAttributeFormat;
    static auto GetVector3() -> VertexAttributeFormat;
    static auto GetVector4() -> VertexAttributeFormat;
    bool operator == ( const VertexAttributeFormat& ) const = default;

    int           mElementCount        {};
    int           mPerElementByteCount {};
    GraphicsType  mPerElementDataType  { GraphicsType::unknown };
  };

  struct VertexDeclaration
  {
    bool operator == ( const VertexDeclaration& ) const = default;

    Attribute             mAttribute         { Attribute::Unknown };
    VertexAttributeFormat mFormat            {};

    //                    Offset of the variable from the vertex buffer
    //                    ie: TAC_OFFSET_OF( MyVertexType, mPosition)
    int                   mAlignedByteOffset {};
  };

  struct VertexDeclarations : public FixedVector< VertexDeclaration, 10 >
  {
    auto CalculateStride() const -> int;
  };

  // $$$ Should this still be called an "Image", since the data parameter was removed?
  struct Image
  {
    int    mWidth   {};
    int    mHeight  {};
    int    mDepth   {};
    TexFmt mFormat  { TexFmt::kUnknown };

    // Note that byte data should be passed as a separate argument,
    // and not as a member of this class
  };

  struct BlendState
  {
    BlendConstants mSrcRGB   { BlendConstants::One };
    BlendConstants mDstRGB   { BlendConstants::OneMinusSrcA };
    BlendMode      mBlendRGB { BlendMode::Add };
    BlendConstants mSrcA     { BlendConstants::One };
    BlendConstants mDstA     { BlendConstants::One };
    BlendMode      mBlendA   { BlendMode::Add };
  };

  struct DepthState
  {
    bool      mDepthTest  {};
    bool      mDepthWrite {};
    DepthFunc mDepthFunc  { DepthFunc::Less };
  };

  struct RasterizerState
  {
    FillMode mFillMode              { FillMode::Solid };
    CullMode mCullMode              { CullMode::None };
    bool     mFrontCounterClockwise { true };
    bool     mMultisample           {};
  };


  // ^^^

  // -----------------------------------------------------------------------------------------------

  enum class PrimitiveTopology
  {
    Unknown = 0,
    PointList,
    TriangleList,
    LineList,
    Count,
  };

  //struct PipelineBindDesc
  //{
  //};

  struct SwapChainParams
  {
    const void* mNWH      {};
    v2i         mSize     {};
    TexFmt      mColorFmt {};
    TexFmt      mDepthFmt {};
    String      mName     {};
  };

  enum class Usage
  {
    // D3D11_USAGE_DEFAULT / GL_DYNAMIC_DRAW / Default heap ( D3D12 )
    Default = 0,

    // D3D11_USAGE_IMMUTABLE / GL_STATIC_DRAW / Default Heap ( D3D12 )
    Static,

    // D3D11_USAGE_DYNAMIC / GL_STREAM_DRAW / Upload Heap ( D3D12 )
    Dynamic,
  };

  enum class CPUAccess
  {
    None = 0b00,
    Read = 0b01, // can be mapped for cpu reading
    Write = 0b10 // can be mapped for cpu writing
  };

  enum class Binding
  {
    None            = 0b00000000,
    ShaderResource  = 0b00000001, // SRV (buffer, texture, ... )
    RenderTarget    = 0b00000010, // RTV
    DepthStencil    = 0b00000100, // DSV
    UnorderedAccess = 0b00001000, // UAV (rwbuffer, rwstructuredbuffer, rwtexture, append/consume)
    ConstantBuffer  = 0b00010000, // CBV
    VertexBuffer    = 0b00100000, // IA vtx buf
    IndexBuffer     = 0b01000000, // IA idx buf
  };

  struct BindingMask
  {
    constexpr operator Binding() const { return mBinding; }
    constexpr operator bool() const    { return mBinding != Binding::None; }
    Binding mBinding{};
  };

  constexpr auto operator | ( Binding lhs, Binding rhs ) -> BindingMask { return { ( Binding )( ( unsigned )lhs | ( unsigned )rhs ) }; }
  constexpr auto operator & ( Binding lhs, Binding rhs ) -> BindingMask { return { ( Binding )( ( unsigned )lhs & ( unsigned )rhs ) }; }


  struct CreateTextureParams
  {
    struct Subresource
    {
      const void* mBytes{};
      int         mPitch{}; // byte count between texel rows (aka stride)
    };

    using Subresources = Span< const Subresource >;

    struct CubemapFace
    {
      Subresources mSubresource;
    };

    using CubemapFaces = Array< CubemapFace, 6 >;

    Image        mImage                  {};
    int          mMipCount               {};
    Subresources mSubresources           {};
    CubemapFaces mCubemapFaces           {};

    Binding      mBinding                { Binding::None };
    Usage        mUsage                  { Usage::Default };

    //           Whether the cpu can read or write to the resource after it's been mapped
    CPUAccess    mCpuAccess              { CPUAccess::None };
    StringView   mOptionalName           {};
    StackFrame   mStackFrame             {};
  };

  struct ReadTextureParams
  {
    TextureHandle mTexture {};
    int           mMip     {};
  };

  struct ReadTextureOutput
  {
    Image        mImage {};
    Vector< u8 > mBytes {};
  };

  enum class GpuBufferMode
  {
    kUndefined = 0,
    kFormatted, // ie: Buffer<uint> gBuffer; (aka a "typed" buffer (?))
    kStructured, // ie: struct MyData { uint a; float b; }; StructuredBuffer<MyData> gBuffer;
    kByteAddress,
  };

  struct CreateBufferParams
  {
    int           mByteCount     {};
    const void*   mBytes         {};
    int           mStride        {}; // used in creating the SRV and used for the input layout
    Usage         mUsage         { Usage::Default };
    Binding       mBinding       { Binding::None };
    CPUAccess     mCpuAccess     { CPUAccess::None };
    GpuBufferMode mGpuBufferMode { GpuBufferMode::kUndefined };

    //            Used if the GpuBufferMode is kFormatted, and for index buffers
    TexFmt        mGpuBufferFmt  { TexFmt::kUnknown };
    String        mOptionalName  {};
    StackFrame    mStackFrame    {};
  };

  struct UpdateTextureParams
  {
    Image                             mSrcImage            {};
    CreateTextureParams::Subresources mSrcSubresource      {};
    int                               mDstSubresourceIndex {};
    v2i                               mDstPos              {};
  };

  struct ProgramParams
  {
    //               mName is used in IDxcUtils::BuildArguments as an optional argument for errors
    //               and include handlers
    //
    //               It's also used for the file stem to save the preprocessed shader, (for PIX?)
    String           mName; // (optional with a single mInput)

    //               Subpaths (no extension) within ProgramAttribs::mDir
    Vector< String > mInputs;

    StackFrame       mStackFrame;
  };

  struct PipelineParams
  {
    ProgramHandle            mProgram           {};
    BlendState               mBlendState        {};
    DepthState               mDepthState        {};
    RasterizerState          mRasterizerState   {};
    FixedVector< TexFmt, 8 > mRTVColorFmts      {};
    TexFmt                   mDSVDepthFmt       { TexFmt::kUnknown };
    VertexDeclarations       mVtxDecls          {};
    PrimitiveTopology        mPrimitiveTopology { PrimitiveTopology::TriangleList };
    String                   mName              {};
    StackFrame               mStackFrame        {};
  };

  // i think like a view could be a higher order construct, like in Tac::Space


  struct UpdateBufferParams
  {
    const void*  mSrcBytes      {};
    int          mSrcByteCount  {};
    int          mDstByteOffset {};
  };

  struct Targets
  {
    TextureHandle mColors[ 8 ] {};
    TextureHandle mDepth       {};
  };

  struct DrawArgs
  {
    // ------------------------------------------------ //
    // No index buffer bound ( vertex buffer optional ) //
    // ------------------------------------------------ //
    int mVertexCount   {};
    int mStartVertex   {};

    // ---------------------------------------------- //
    // Index buffer bound ( vertex buffer optional )  //
    // ---------------------------------------------- //
    int mIndexCount    {};
    int mStartIndex    {};
  };

  struct IBindlessArray
  {
    struct Params
    {
      HandleType      mHandleType {};
      Render::Binding mBinding    {};
    };

    struct Binding
    {
      Binding() = default;
      Binding( int );
      bool IsValid() const;
      auto GetIndex() const -> int;
    private:
      int mIndex{ -1 };
    };

    IBindlessArray( Params );
    virtual ~IBindlessArray() = default;
    virtual auto Bind( ResourceHandle, Errors& ) -> Binding= 0;
    virtual void Unbind( Binding ) = 0;

  protected:
    HandleType      mHandleType {};
    Render::Binding mBinding    {};
  };

  struct IShaderVar
  {
    virtual ~IShaderVar() = default;
    virtual void SetResource( ResourceHandle )             = 0;
    virtual void SetResourceAtIndex( ResourceHandle, int ) = 0;
    virtual void SetBindlessArray( IBindlessArray* )       = 0;
  };

  struct CreateSamplerParams
  {
    Filter     mFilter {};
    StringView mName   {};
  };

  struct IContext
  {
    struct Scope
    {
      Scope( IContext* = nullptr );
      ~Scope();
      auto operator ->() -> IContext*;
      auto GetContext() -> IContext*;

    private:
      IContext* mContext {};
    };

    virtual ~IContext() = default;
    virtual void SetViewport( v2i ) = 0;
    virtual void SetScissor( v2i ) = 0;
    virtual void SetRenderTargets( Targets ) = 0;
    virtual void SetPrimitiveTopology( PrimitiveTopology ) = 0;
    virtual void SetPipeline( PipelineHandle ) = 0;
    virtual void SetSynchronous() = 0;

    // represents a region of time ( from the call till the end of scope  StringView )
    virtual void DebugEventBegin( StringView ) = 0;
    virtual void DebugEventEnd() = 0;

    // represents a single point in time
    virtual void DebugMarker( StringView ) = 0;

    virtual void ClearColor( TextureHandle, v4 ) = 0;
    virtual void ClearDepth( TextureHandle, float ) = 0;

    virtual void SetVertexBuffer( BufferHandle ) = 0;
    virtual void SetIndexBuffer( BufferHandle ) = 0;

    //                                       | hack?/todo? this makes it so that i allocate the dyn buffer
    //                                       | once per frame in this function, but then i have to group all
    //                                       | the updates together in a span.
    //                                       |
    //                                       | it would be nicer to just if(first call this frame){allocate buf}
    //                                       v then i can call updatebuffer from multiple places.
    virtual void UpdateBuffer( BufferHandle, Span< const UpdateBufferParams >, Errors& ) = 0;

#if 1
    template< typename T >
    void UpdateBufferSimple( BufferHandle h, const T& t, Errors& errors )
    {
      static_assert( !kIsPointer< T > );
      const UpdateBufferParams params
      { 
        .mSrcBytes     { &t },
        .mSrcByteCount { sizeof( T ) },
      };
      Span< const UpdateBufferParams > span{ params };
      UpdateBuffer( h, span, errors ); 
    }
#endif

    virtual void UpdateTexture( TextureHandle, UpdateTextureParams, Errors& ) = 0;

    virtual void Draw( DrawArgs ) = 0;
    virtual void Dispatch( v3i ) = 0;
    virtual void Execute( Errors& ) = 0;
    virtual void CommitShaderVariables() = 0;

  protected:
    virtual void Retire() = 0;
  };

  struct RenderApi
  {
    struct InitParams
    {
      int      mMaxGPUFrameCount { 2 }; // aka "frames in-flight"
      UTF8Path mShaderOutputPath {};
    };

    static void Init( InitParams, Errors& );
    static void Uninit();
    static auto GetMaxGPUFrameCount() -> int;
    static auto GetShaderOutputPath() -> UTF8Path;
    static auto GetRenderDevice() -> IDevice*;
    static void SetRenderDevice( IDevice* );
    static void BeginRenderFrame( Errors& );
    static void EndRenderFrame( Errors& );
    static auto GetCurrentRenderFrameIndex() -> u64;
  };

  struct NDCAttribs
  {
    // (-1, 1) for opengl, (0, 1) for directx
    float mMinZ;
    float mMaxZ;
  };

  struct ProgramAttribs
  {
    StringView mDir {}; // for directx: "assets/hlsl/"
    StringView mExt {}; // for directx: ".hlsl"
  };

  struct IDevice
  {
    struct Info
    {
      NDCAttribs     mNDCAttribs;
      ProgramAttribs mProgramAttribs;
    };

    virtual ~IDevice() = default;
    virtual void Init( Errors& )                                                  = 0;
    virtual void Uninit()                                                         = 0;
    virtual void WaitForIdle( Errors& )                                           = 0;
    virtual void BeginRenderFrame( Errors& )                                      = 0;
    virtual void EndRenderFrame( Errors& )                                        = 0;
    virtual auto GetInfo() const -> Info                                          = 0;
    virtual auto CreatePipeline( PipelineParams, Errors& ) -> PipelineHandle      = 0;
    virtual auto GetShaderVariable( PipelineHandle, StringView ) -> IShaderVar*   = 0;
    virtual void DestroyPipeline( PipelineHandle )                                = 0;
    virtual auto CreateProgram( ProgramParams, Errors& ) -> ProgramHandle         = 0;
    virtual auto GetProgramBindings_TEST( ProgramHandle ) -> String               = 0;
    virtual void DestroyProgram( ProgramHandle )                                  = 0;
    virtual auto CreateSampler( CreateSamplerParams ) -> SamplerHandle            = 0;
    virtual void DestroySampler( SamplerHandle )                                  = 0;
    virtual auto CreateSwapChain( SwapChainParams, Errors& ) -> SwapChainHandle   = 0;
    virtual void ResizeSwapChain( SwapChainHandle, v2i, Errors& )                 = 0;
    virtual auto GetSwapChainColorFmt( SwapChainHandle ) -> TexFmt                = 0;
    virtual auto GetSwapChainDepthFmt( SwapChainHandle ) -> TexFmt                = 0;
    virtual void DestroySwapChain( SwapChainHandle )                              = 0;
    virtual auto GetSwapChainCurrentColor( SwapChainHandle ) -> TextureHandle     = 0;
    virtual auto GetSwapChainDepth( SwapChainHandle ) -> TextureHandle            = 0;
    virtual void Present( SwapChainHandle, Errors& )                              = 0;
    virtual auto GetPresentCount() const -> u64                                   = 0;
    virtual auto CreateBuffer( CreateBufferParams, Errors& ) -> BufferHandle      = 0;
    virtual void DestroyBuffer( BufferHandle )                                    = 0;
    virtual auto CreateTexture( CreateTextureParams, Errors& ) -> TextureHandle   = 0;
    virtual void DestroyTexture( TextureHandle )                                  = 0;
    virtual auto ReadTextureSync( ReadTextureParams, Errors& ) -> ReadTextureOutput = 0;
    virtual auto GetBindlessIndex( ResourceHandle ) -> int                        = 0;
    virtual auto CreateRenderContext( Errors& ) -> IContext::Scope                = 0;
    virtual auto CreateBindlessArray( IBindlessArray::Params ) -> IBindlessArray* = 0;
    virtual void DestroyBindlessArray( IBindlessArray* )                          = 0;
  };
}

#define TAC_RENDER_GROUP_BLOCK( ctx, str ) ctx->DebugEventBegin( str ); TAC_ON_DESTRUCT( ctx->DebugEventEnd() )

