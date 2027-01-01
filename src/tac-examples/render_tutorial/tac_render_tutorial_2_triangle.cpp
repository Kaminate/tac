#include "tac_render_tutorial_2_triangle.h" // self-inc

#include "tac-desktop-app/desktop_app/tac_iapp.h"
#include "tac-std-lib/error/tac_error_handling.h"
#include "tac-engine-core/window/tac_app_window_api.h"
#include "tac-engine-core/window/tac_window_backend.h"

namespace Tac
{
  // -----------------------------------------------------------------------------------------------


  struct Vertex
  {
    NDCSpacePosition3 mPos;
    LinearColor3 mCol;
  };

  // -----------------------------------------------------------------------------------------------

  static auto GetVertexDeclarations() -> Render::VertexDeclarations
  {
    const Render::VertexDeclaration vtxDeclPos
    {
      .mAttribute         { Render::Attribute::Position },
      .mFormat            { Render::VertexAttributeFormat::GetVector3() },
      .mAlignedByteOffset { TAC_OFFSET_OF( Vertex, mPos ) },
    };

    const Render::VertexDeclaration vtxDeclCol
    {
      .mAttribute         { Render::Attribute::Color },
      .mFormat            { Render::VertexAttributeFormat::GetVector3() },
      .mAlignedByteOffset { TAC_OFFSET_OF( Vertex, mCol ) },
    };

    Render::VertexDeclarations vtxDecls;
    vtxDecls.push_back( vtxDeclPos );
    vtxDecls.push_back( vtxDeclCol );
    return vtxDecls;
  }

  // -----------------------------------------------------------------------------------------------

  HelloTriangle::HelloTriangle( App::Config cfg ) : App{ cfg } {}

  void HelloTriangle::Init( Errors& errors )
  {

    mColorFormat = AppWindowApi::GetSwapChainColorFormat();
    mDepthFormat = AppWindowApi::GetSwapChainDepthFormat();

    TAC_CALL( InitWindow( errors ) );
    TAC_CALL( InitVertexBuffer( errors ) );
    TAC_CALL( InitShader( errors ) );
    TAC_CALL( InitRootSig( errors ) );
  }

  void HelloTriangle::InitWindow( Errors& errors )
  {
      TAC_CALL( mWindowHandle = RenderTutorialCreateWindow( mConfig.mName, errors ) );
  }

  void HelloTriangle::InitShader( Errors& errors )
  {
    Render::IDevice* renderDevice{ Render::RenderApi::GetRenderDevice() };
    const Render::ProgramParams paramsPulling     { .mInputs { "HelloTriangleVertexPulling" }, };
    const Render::ProgramParams paramsInputLayout { .mInputs { "HelloTriangleInputLayout" }, };
    TAC_CALL( mShaderInputLayout = renderDevice->CreateProgram( paramsInputLayout, errors ) );
    TAC_CALL( mShaderPulling = renderDevice->CreateProgram( paramsPulling, errors ) );
  }

  void HelloTriangle::InitVertexBuffer( Errors& errors )
  {
    const Vertex triangleVertices[]
    {
      Vertex
      {
        .mPos { NDCSpacePosition3{0.0f, 0.25f , 0.0f} },
        .mCol { LinearColor3{ 1.0f, 0.0f, 0.0f }}
      },
      Vertex
      {
        .mPos { NDCSpacePosition3{ -0.25f, -0.25f , 0.0f} },
        .mCol { LinearColor3{ 0.0f, 1.0f, 0.0f }}
      },
      Vertex
      {
        .mPos { NDCSpacePosition3{ 0.25f, -0.25f , 0.0f} },
        .mCol { LinearColor3{ 0.0f, 0.0f, 1.0f }}
      },
    };

    Render::IDevice* renderDevice{ Render::RenderApi::GetRenderDevice() };
    const Render::CreateBufferParams params
    {
      .mByteCount     { sizeof( triangleVertices ) },
      .mBytes         { triangleVertices },
      .mStride        { sizeof( Vertex ) },
      .mUsage         { Render::Usage::Static },
      .mBinding       { Render::Binding::ShaderResource | Render::Binding::VertexBuffer },
      .mGpuBufferMode { Render::GpuBufferMode::kByteAddress },
      .mOptionalName  { "tri verts" },
    };
    mVtxBuf = renderDevice->CreateBuffer( params, errors );
  }

  void HelloTriangle::InitRootSig( Errors& errors )
  {
    Render::IDevice* renderDevice{ Render::RenderApi::GetRenderDevice() };

    const Render::VertexDeclarations vtxDecls{ GetVertexDeclarations() };

    const Render::PipelineParams paramsPulling
    {
      .mProgram      { mShaderPulling },
      .mRTVColorFmts { mColorFormat },
      .mDSVDepthFmt  { mDepthFormat },
    };

    const Render::PipelineParams paramsInputLayout
    {
      .mProgram      { mShaderInputLayout },
      .mRTVColorFmts { mColorFormat },
      .mDSVDepthFmt  { mDepthFormat },
      .mVtxDecls     { vtxDecls },
    };

    TAC_CALL( mPipelinePulling = renderDevice->CreatePipeline( paramsPulling, errors ) );
    TAC_CALL( mPipelineInputLayout = renderDevice->CreatePipeline( paramsInputLayout, errors ) );
  }

  void HelloTriangle::Render( RenderParams , Errors& errors )
  {
    // Test vertex pulling vs input layout by flipping it every frame
    mVertexPulling = !mVertexPulling;

    
    const v2i windowSize{ AppWindowApi::GetSize( mWindowHandle ) };
    Render::SwapChainHandle swapChain { AppWindowApi::GetSwapChainHandle( mWindowHandle ) };
    Render::IDevice* renderDevice{ Render::RenderApi::GetRenderDevice() };
    Render::TextureHandle swapChainColor { renderDevice->GetSwapChainCurrentColor( swapChain ) };
    Render::TextureHandle swapChainDepth { renderDevice->GetSwapChainDepth( swapChain ) };

    TAC_DECL( Render::IContext::Scope renderContext{ renderDevice->CreateRenderContext( errors ) } );
    const Render::Targets renderTargets { .mColors{ swapChainColor } };
    const v4 clearColor{ 0.5f, 0.8f, 1, 0 };

    renderContext->SetRenderTargets( renderTargets );

    if( mVertexPulling )
      renderContext->SetPipeline( mPipelinePulling );
    else
      renderContext->SetPipeline( mPipelineInputLayout );

    renderContext->SetViewport( windowSize );
    renderContext->SetScissor( windowSize );
    renderContext->SetPrimitiveTopology( Render::PrimitiveTopology::TriangleList );
    renderContext->ClearColor( swapChainColor, clearColor );
    renderContext->ClearDepth( swapChainDepth, 1 );

    if( mVertexPulling )
    {
      Render::IShaderVar* shaderVar {
        renderDevice->GetShaderVariable( mPipelinePulling, "VertexBuffer" ) };
      shaderVar->SetResource( mVtxBuf );
      renderContext->CommitShaderVariables();
    }
    else
    {
      renderContext->SetVertexBuffer( mVtxBuf );
    }

    const Render::DrawArgs drawArgs
    {
      .mVertexCount { 3 },
    };
    renderContext->Draw( drawArgs );

    TAC_CALL( renderContext->Execute( errors ) );
    
    TAC_CALL( renderDevice->Present( swapChain, errors ) );
  }

  App* App::Create()
  {
    const App::Config config
    {
      .mName { "Hello Triangle" },
    };
    return TAC_NEW HelloTriangle( config );
  };

} // namespace Tac

