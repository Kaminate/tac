#include "tac_examples.h"

#include "tac-desktop-app/desktop_app/tac_iapp.h"
#include "tac-ecs/renderpass/game/tac_game_presentation.h"
#include "tac-ecs/world/tac_world.h"
#include "tac-engine-core/graphics/camera/tac_camera.h"
#include "tac-engine-core/graphics/debug/tac_debug_3d.h"
#include "tac-engine-core/graphics/ui/imgui/tac_imgui.h"
#include "tac-engine-core/hid/tac_app_keyboard_api.h"
#include "tac-engine-core/settings/tac_settings_node.h"
#include "tac-engine-core/shell/tac_shell.h"
#include "tac-engine-core/window/tac_app_window_api.h"
#include "tac-engine-core/window/tac_window_handle.h"
#include "tac-examples/tac_examples_registry.h"
#include "tac-examples/tac_examples_state_machine.h"
#include "tac-rhi/render3/tac_render_api.h"
#include "tac-std-lib/error/tac_error_handling.h"
#include "tac-std-lib/math/tac_math.h"
#include "tac-engine-core/os/tac_os.h"

namespace Tac
{
  struct ExampleState : public App::IState
  {
    ExampleState() { mWorld.mDebug3DDrawData = &mDebug3DDrawData; }

    Debug3DDrawData mDebug3DDrawData {};
    World           mWorld           {};
    Camera          mCamera          {};
  };

  Example::Example()
  {
    mWorld = TAC_NEW World;
    mWorld->mDebug3DDrawData = &mDebug3DDrawData;
    mCamera = TAC_NEW Camera
    {
      .mPos      { 0, 0, 5 },
      .mForwards { 0, 0, -1 },
      .mRight    { 1, 0, 0 },
      .mUp       { 0, 1, 0 }
    };
  }

  Example::~Example() = default;

  static WindowHandle       sNavWindow;
  static WindowHandle       sDemoWindow;
  static Debug3DDrawBuffers sDebug3DDrawBuffers;

  static void ExamplesInitCallback( Errors& errors )
  {
    SpaceInit();
    TAC_CALL( GamePresentation::Init( errors ) );

    // nav
    //const int x { 50 };
    //const int y { 50 };
    //const int w { 400 };
    //const int h { 200 };
    //const int spacing { 50 };

    // demo
    //const int size { 600 };

    //sNavWindow = CreateTrackedWindow( "Example.Nav", x, y, w, h );
    //sDemoWindow = CreateTrackedWindow( "Example.Demo", x + w + spacing, y, size, size  );
    //QuitProgramOnWindowClose( sNavWindow );

    ExampleRegistryPopulate();
    SettingsNode childNode{ Shell::sShellSettings.GetChild( "Example.Name" ) };
    const String settingExampleName { childNode.GetValueWithFallback( "" ).mString };
    const int    settingExampleIndex { GetExampleIndex( settingExampleName ) };
    ExampleStateMachine::SetNextExample( settingExampleIndex );
  }

  static void ExamplesUninitCallback()
  {
    ExampleStateMachine::ClearCurrExample();
    GamePresentation::Uninit();
  }

  static void ExampleSelectorWindow( Errors& )
  {
    ImGuiSetNextWindowStretch();
    static bool showWindow { true };
    if( !showWindow )
      return;

    //ImGuiSetNextWindowHandle( sNavWindow );
    if( !ImGuiBegin( "Examples Selector" ) )
      return;

    TAC_ON_DESTRUCT( ImGuiEnd() );

    if( ImGuiButton( "Close Window" ) )
      showWindow = false;

    sNavWindow = ImGuiGetWindowHandle();

    int offset {  };
    int iSelected { -1 };
    const int iCurrent { ExampleStateMachine::GetCurrExampleIndex() };
    const int n { GetExampleCount() };
    if( Example* ex { ExampleStateMachine::GetCurrExample()  })
    {
      ImGuiText( String()
                 + "Current Example ("
                 + ToString( iCurrent + 1 )
                 + "/"
                 + ToString( n )
                 + "): "
                 + ex->mName );
      offset -= ImGuiButton( "Prev" ) ? 1 : 0;
      ImGuiSameLine();
      offset += ImGuiButton( "Next" ) ? 1 : 0;
    }

    if( ImGuiCollapsingHeader( "Select Example", ImGuiNodeFlags_DefaultOpen ) )
    {
      TAC_IMGUI_INDENT_BLOCK;
      for( int i {  }; i < n; ++i )
        if( ImGuiSelectable( GetExampleName(i), i == iCurrent ) )
          iSelected = i;
    }

    if( offset )
      ExampleStateMachine::SetNextExample( iCurrent + offset );

    if( iSelected != -1 )
      ExampleStateMachine::SetNextExample( iSelected );
  }

  static void ExampleDemoWindow( Errors& errors )
  {
    ImGuiSetNextWindowStretch();
    ImGuiSetNextWindowDisableBG();
    //ImGuiSetNextWindowHandle( sDemoWindow );
    if( !ImGuiBegin( "Examples Demo" ) )
      return;

    sDemoWindow = ImGuiGetWindowHandle();
    TAC_ON_DESTRUCT( ImGuiEnd() );
    const int iOld{ ExampleStateMachine::GetCurrExampleIndex() };
    TAC_CALL( ExampleStateMachine::Update( errors ) );
    const int iNew { ExampleStateMachine::GetCurrExampleIndex() };
    if( iOld != iNew )
    {
      Shell::sShellSettings.GetChild( "Example.Name" ).SetValue( GetExampleName( iNew ) );
    }
  }

  static void ExamplesRenderCallback( App::RenderParams appRenderParams, Errors& errors )
  {
    if( !sDemoWindow.IsValid() || !AppWindowApi::IsShown( sDemoWindow ) )
      return;

    const v2i windowSize{ AppWindowApi::GetSize( sDemoWindow ) };
    ExampleState* state{ ( ExampleState* )appRenderParams.mNewState };
    if( !state )
      return;

    const Render::SwapChainHandle swapChain{ AppWindowApi::GetSwapChainHandle( sDemoWindow ) };
    Render::IDevice* renderDevice{ Render::RenderApi::GetRenderDevice() };
    const Render::TextureHandle backbufferColor{
      renderDevice->GetSwapChainCurrentColor( swapChain ) };
    const Render::TextureHandle backbufferDepth{
      renderDevice->GetSwapChainDepth( swapChain ) };
    TAC_DECL( Render::IContext::Scope renderContextScope{
      renderDevice->CreateRenderContext( errors ) } );
    Render::IContext* renderContext{renderContextScope.GetContext()};
    renderContext->ClearColor( backbufferColor, v4( 0, 0, 0, 1 ) );
    renderContext->ClearDepth( backbufferDepth, 1.0f );

    const GamePresentation::RenderParams gamePresentationRenderParams
    {
      .mContext            { renderContext },
      .mWorld              { &state->mWorld },
      .mCamera             { &state->mCamera },
      .mViewSize           { windowSize },
      .mColor              { backbufferColor },
      .mDepth              { backbufferDepth },
      .mBuffers            { &sDebug3DDrawBuffers },
    };
    TAC_CALL( GamePresentation::Render( gamePresentationRenderParams, errors ) );
    TAC_CALL( renderContext->Execute( errors ) );
  }

  static void CloseAppWhenAllWindowsClosed()
  {
    static bool anyEverOpen{};
    const bool anyOpen{ AppWindowApi::IsOpen( sNavWindow ) || AppWindowApi::IsOpen( sDemoWindow ) };
    anyEverOpen |= anyOpen;
    if( anyEverOpen && !anyOpen )
      OS::OSAppStopRunning();
  }

  static void ExamplesUpdateCallback( Errors& errors )
  {
    if( AppKeyboardApi::IsPressed( Key::Escape ) )
      OS::OSAppStopRunning();

    TAC_CALL( ExampleDemoWindow( errors ) );
    TAC_CALL( ExampleSelectorWindow( errors ) );
    CloseAppWhenAllWindowsClosed();
  }

  struct ExamplesApp : public App
  {
    ExamplesApp( const Config& config ) : App( config ) {}
    void Init( Errors& errors ) override { ExamplesInitCallback( errors ); }

    void Update( Errors& errors ) override
    {
      ExamplesUpdateCallback( errors );
    }

    void Render( RenderParams renderParams, Errors& errors ) override
    {
      ExamplesRenderCallback( renderParams, errors );
    }

    //void Present( Errors& ) override
    //{
      //const SysWindowApi windowApi{ presentParams.mWindowApi };
      //const WindowHandle handles[]{ sNavWindow, sDemoWindow };
      //for( WindowHandle handle : handles )
      //{
      //  if( AppWindowApi::IsShown( handle ) )
      //  {
      //    const Render::SwapChainHandle swapChain{ AppWindowApi::GetSwapChainHandle( handle ) };
      //    Render::IDevice* renderDevice{ Render::RenderApi::GetRenderDevice() };
      //    TAC_CALL( renderDevice->Present( swapChain, errors ) );
      //  }
      //}
    //}

    auto GameState_Create() -> State override { return TAC_NEW ExampleState; }

    void GameState_Update( IState* state ) override
    {
      if( Example * ex{ ExampleStateMachine::GetCurrExample() } )
      {
        ( ( ExampleState* )state )->mCamera = *ex->mCamera;
        ( ( ExampleState* )state )->mWorld.DeepCopy( *ex->mWorld );
      }
    }

    void Uninit() override { ExamplesUninitCallback(); }
  };

  auto App::Create() -> App*
  {
    return TAC_NEW ExamplesApp( App::Config{ .mName { "Examples" } } );
  }

  auto Example::GetWorldspaceKeyboardDir() -> v3
  {
    v3 force{};
    force += AppKeyboardApi::IsPressed( Key::W ) ? mCamera->mUp : v3{};
    force += AppKeyboardApi::IsPressed( Key::A ) ? -mCamera->mRight : v3{};
    force += AppKeyboardApi::IsPressed( Key::S ) ? -mCamera->mUp : v3{};
    force += AppKeyboardApi::IsPressed( Key::D ) ? mCamera->mRight : v3{};
    if( const float q{ force.Quadrance() }; q )
      force /= Sqrt( q );

    return force;
  }

  auto Example::GetFileAssetPath( const char* filename ) -> AssetPathString
  {
    AssetPathString result;
    result += "assets/";
    result += App::Instance()->GetConfig().mName;
    result += "/";
    result += filename;
    return result;
  }

} // namespace Tac
