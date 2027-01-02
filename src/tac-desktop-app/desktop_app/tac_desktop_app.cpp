#include "tac_desktop_app.h" // self-inc

#include "tac-desktop-app/desktop_app/tac_desktop_app_error_report.h"
#include "tac-desktop-app/desktop_app/tac_iapp.h"
#include "tac-desktop-app/desktop_event/tac_desktop_event.h"
#include "tac-engine-core/asset/tac_asset_hash_cache.h"
#include "tac-engine-core/assetmanagers/tac_model_asset_manager.h"
#include "tac-engine-core/assetmanagers/tac_texture_asset_manager.h"
#include "tac-engine-core/framememory/tac_frame_memory.h"
#include "tac-engine-core/graphics/debug/tac_debug_3d.h"
#include "tac-engine-core/graphics/tac_renderer_util.h"
#include "tac-engine-core/graphics/ui/imgui/tac_imgui_state.h"
#include "tac-engine-core/graphics/ui/tac_font.h"
#include "tac-engine-core/graphics/ui/tac_ui_2d.h"
#include "tac-engine-core/hid/controller/tac_controller_input.h"
#include "tac-engine-core/hid/tac_keyboard_backend.h"
#include "tac-engine-core/job/tac_job_queue.h"
#include "tac-engine-core/net/tac_net.h"
#include "tac-engine-core/os/tac_os.h"
#include "tac-engine-core/platform/tac_platform.h"
#include "tac-engine-core/profile/tac_profile.h"
#include "tac-engine-core/settings/tac_settings_root.h"
#include "tac-engine-core/shell/tac_shell.h"
#include "tac-engine-core/shell/tac_shell_time.h"
#include "tac-engine-core/window/tac_app_window_api.h"
#include "tac-rhi/render3/tac_render_api.h"
#include "tac-std-lib/algorithm/tac_algorithm.h"
#include "tac-std-lib/dataprocess/tac_log.h"
#include "tac-std-lib/filesystem/tac_filesystem.h"
#include "tac-std-lib/memory/tac_memory_util.h" // FormatBytes
#include "tac-std-lib/preprocess/tac_preprocessor.h"
#include "tac-std-lib/string/tac_string.h"

#include <thread>

namespace Tac
{
  static UniquePtr< App > sApp;
  static App::State       sPrevState;
  static App::State       sCurrState;
  static DesktopApp       sDesktopApp;
  static SettingsRoot     sSettingsRoot;
  static const bool       sVerbose;
  static GameTime         sRenderDelay;
  static int              sNumRenderFramesSincePrevSimFrame;
  
  static auto ImGuiToPlatformMouseCursor( ImGuiMouseCursor imguiCursor ) -> PlatformMouseCursor
  {
    switch( imguiCursor )
    {
    case ImGuiMouseCursor::kNone:        return PlatformMouseCursor::kNone;
    case ImGuiMouseCursor::kArrow:       return PlatformMouseCursor::kArrow;
    case ImGuiMouseCursor::kResizeNS:    return PlatformMouseCursor::kResizeNS;
    case ImGuiMouseCursor::kResizeEW:    return PlatformMouseCursor::kResizeEW;
    case ImGuiMouseCursor::kResizeNE_SW: return PlatformMouseCursor::kResizeNE_SW;
    case ImGuiMouseCursor::kResizeNW_SE: return PlatformMouseCursor::kResizeNW_SE;
    case ImGuiMouseCursor::kResizeNS_EW: return PlatformMouseCursor::kResizeNSEW;
    default: TAC_ASSERT_INVALID_CASE( imguiCursor ) ; return {};
    }
  }

  static void DesktopAppUpdateSimulation( Errors& errors )
  {
    TAC_PROFILE_BLOCK;

    TAC_PROFILE_BLOCK_NAMED( "frame" );

    ImGuiBeginFrame( BeginFrameData
    {
      .mElapsedSeconds      { GameTimer::GetElapsedTime() },
      .mMouseHoveredWindow  { Platform::PlatformGetMouseHoveredWindow() },
    } );

    ControllerApi::UpdateJoysticks();

    TAC_CALL( sApp->Update( errors ) );

    TAC_CALL( ImGuiEndFrame( errors ) );

    AppKeyboardApiBackend::sGameKeyboardBackend.Sync();
    AppKeyboardApiBackend::sUIKeyboardBackend.Sync();

    Swap( sPrevState, sCurrState );

    sApp->GameState_Update( sCurrState );
    if( sCurrState )
    {
      sCurrState->mFrameIndex = GameTimer::GetElapsedFrames();
      sCurrState->mGameTime = GameTimer::GetElapsedTime();
    }

    sNumRenderFramesSincePrevSimFrame = 0;
  }

  static void DesktopAppRender( Errors& errors )
  {
      TAC_PROFILE_BLOCK;

      Render::RenderApi::BeginRenderFrame( errors );
      TAC_ON_DESTRUCT( Render::RenderApi::EndRenderFrame( errors ) );

      // Interpolate between game states and render
      //
      // Explanation:
      //   Suppose we have game states A, B, and C, except C doesn't exist yet, because C is in
      //   the future. If the current time is 25% of the way from B to C, we render (75% A + 25% B).
      //   This adds one step of latency instead of mispredicting (the alternative is
      //   extrapolating to 125% B)

      if( !sCurrState || !sPrevState || !sCurrState->mFrameIndex )
        return;

      const float t{ GameTimer::GetInterpolationT() };
      if( sVerbose )
        LogApi::LogMessagePrintLine( String() + "t: " + ToString( t ) );

      TAC_CALL( FontApi::UpdateGPU( errors ) );
      TAC_CALL( ImGuiPlatformRenderFrameBegin( errors ) );
      if( sCurrState->mGameTime.mSeconds > sRenderDelay )
      {
        TAC_CALL( sApp->Render(
          App::RenderParams
          {
            .mOldState    { sPrevState }, // A
            .mNewState    { sCurrState }, // B
            .mT           { t }, // inbetween B and (future) C, but used to lerp A and B
            .mGameTime    { Lerp( sPrevState->mGameTime.mSeconds, sCurrState->mGameTime.mSeconds, t ) },
          }, errors ) );
        TAC_CALL( ImGuiPlatformRender( errors ) );
      }

      static PlatformMouseCursor oldCursor{ PlatformMouseCursor::kNone };
      const PlatformMouseCursor newCursor{ ImGuiToPlatformMouseCursor( ImGuiGlobals::mMouseCursor ) };
      if( oldCursor != newCursor )
      {
        oldCursor = newCursor;
        Platform::PlatformSetMouseCursor( newCursor );
        if( sVerbose )
          LogApi::LogMessagePrintLine( "set mouse cursor : " + ToString( ( int )newCursor ) );
      }

      for( ImGuiDesktopWindowImpl* desktopWindow : ImGuiGlobals::mDesktopWindows )
      {
        if( desktopWindow->mRequestedPosition.HasValue() )
        {
          const v2i windowPos{ AppWindowApi::GetPos( desktopWindow->mWindowHandle ) };
          const v2i windowPosRequest{ desktopWindow->mRequestedPosition.GetValue() };
          if( windowPos != windowPosRequest )
          {
            AppWindowApi::SetPos( desktopWindow->mWindowHandle, windowPosRequest );
          }
        }

        if( desktopWindow->mRequestedSize.HasValue() )
        {
          const v2i windowSize{ AppWindowApi::GetSize( desktopWindow->mWindowHandle ) };
          const v2i windowSizeRequest{ desktopWindow->mRequestedSize.GetValue() };
          if( windowSize != windowSizeRequest )
            AppWindowApi::SetSize( desktopWindow->mWindowHandle, windowSizeRequest );
        }
      }

      if( sCurrState->mGameTime.mSeconds > sRenderDelay )
      {
        //TAC_CALL( sApp->Present( errors ) );
        TAC_CALL( ImGuiPlatformPresent( errors ) );
        TAC_CALL( AppWindowMgr::RenderPresent( errors ) );
      }

      sNumRenderFramesSincePrevSimFrame++;
  }

  void DesktopApp::Init( Errors& errors )
  {
    sApp = App::Create();
    FrameMemoryInitThreadAllocator( 1024 * 1024 * 10 );
    Shell::sShellAppName = sApp->GetConfig().mName;
    Shell::sShellStudioName = sApp->GetConfig().mStudioName;
    TAC_CALL( Shell::sShellPrefPath = OS::OSGetApplicationDataPath( errors ) );
    TAC_ASSERT( !Shell::sShellAppName.empty() );
    TAC_ASSERT( !Shell::sShellStudioName.empty() );
    TAC_ASSERT( !Shell::sShellPrefPath.empty() );

    // macos: /Users/Nate/Library/Application Support/Studio/Project
    // win32: C:/Users/Nate/AppData/Roaming/Studio/Project
    TAC_RAISE_ERROR_IF( !Shell::sShellPrefPath.Exists(),
                        String() + "app data path " + Shell::sShellPrefPath + " doesnt exist" );
    LogApi::LogSetPath( Shell::sShellPrefPath / ( Shell::sShellAppName + ".tac.log" ) );
    const UTF8Path settingsPath{ Shell::sShellPrefPath / ( Shell::sShellAppName + ".tac.cfg" ) };
    TAC_CALL( sSettingsRoot.Init( settingsPath, errors ) );
    Shell::sShellSettings = sSettingsRoot.GetRootNode();
    TAC_CALL( AssetHashCache::Init( errors ) );
    if( sVerbose )
      LogApi::LogMessagePrintLine( "DesktopApp::Init" );

    TAC_CALL( Render::RenderApi::Init(
      Render::RenderApi::InitParams
      {
        .mShaderOutputPath { Shell::sShellPrefPath },
      }, errors ) );
    Job::JobQueueInit();
    TAC_CALL( TextureAssetManager::Init( errors ) );
    ModelAssetManager::Init();
    TAC_CALL( LocalizationLoad( "assets/localization.txt", errors ) );
    TAC_CALL( Render::DefaultCBufferPerFrame::Init( errors ) );
    TAC_CALL( Render::DefaultCBufferPerObject::Init( errors ) );
    TAC_CALL( Render::CBufferLights::Init( errors ) );
    TAC_CALL( UI2DCommonDataInit( errors ) );
    TAC_CALL( Debug3DCommonDataInit( errors ) );
#if TAC_FONT_ENABLED()
    TAC_CALL( FontApi::Init( errors ) );
#endif
    TAC_CALL( ImGuiInit(
      ImGuiInitParams
      {
        .mMaxGpuFrameCount { Render::RenderApi::GetMaxGPUFrameCount() },
        .mSettingsNode     { sSettingsRoot.GetRootNode() },
      }, errors ) );
    TAC_CALL( sApp->Init( errors ) );
    sCurrState = sApp->GameState_Create();
    sPrevState = sApp->GameState_Create();
  }

  void DesktopApp::Run( Errors& errors )
  {
    while( OS::OSAppIsRunning() )
    {
      ProfileSetFrameBegin();
      FrameMemoryBeginFrame();
      TAC_CALL( Platform::PlatformFrameBegin( errors ) ); // poll wndproc
      TAC_CALL( DesktopEventApi::ApplyQueuedEvents( errors ) ); // apply queued wndproc events to keyboard/window state
      TAC_CALL( Platform::PlatformFrameEnd( errors ) );
      //TAC_CALL( Network::NetApi::Update( errors ) );
      TAC_CALL( sSettingsRoot.Tick( errors ) );
      LogApi::LogUpdate();

      GameTimer::Tick();
      while( GameTimer::TryStep() )
        TAC_CALL( DesktopAppUpdateSimulation( errors ) );

      const u64 presentCount{ Render::RenderApi::GetRenderDevice()->GetPresentCount() };
      TAC_CALL( DesktopAppRender( errors ) );

      // Dont max out cpu usage (if vsync hasent blocked on present)
      if( Render::RenderApi::GetRenderDevice()->GetPresentCount() == presentCount
          && !sApp->GetConfig().mPacesItself )
        std::this_thread::sleep_for( std::chrono::milliseconds( 1 ) ); // ~15ms on Windows
    }
  }

  void DesktopApp::Uninit()
  {
    Job::JobQueueUninit();

    if( Errors errors; Render::RenderApi::GetRenderDevice()->WaitForIdle( errors ), errors )
      LogApi::LogMessagePrintLine( errors.ToString(), LogApi::kError );

    sPrevState = {};
    sCurrState = {};
    sApp->Uninit();

    ImGuiUninit();

  #if TAC_FONT_ENABLED()
    FontApi::Uninit();
  #endif

    Debug3DCommonDataUninit();
    UI2DCommonDataUninit();
    Render::CBufferLights::Uninit();
    Render::DefaultCBufferPerObject::Uninit();
    Render::DefaultCBufferPerFrame::Uninit();

    LocalizationUnload();

    ModelAssetManager::Uninit();
    Render::RenderApi::Uninit();
    AssetHashCache::Uninit();

    if( Errors errors; sSettingsRoot.Flush( errors ), errors )
      LogApi::LogMessagePrintLine( errors.ToString(), LogApi::kError );

    sApp.clear();
  }


  void DesktopApp::DebugImGui( Errors& errors )
  {
    if( ImGuiCollapsingHeader( "DesktopApp::DebugImGui" ) )
    {
      TAC_IMGUI_INDENT_BLOCK;
      ImGuiText( String()
        + "Frame memory peak: "
        + FormatBytes( FrameMemoryGetPeakByteCount() ) + " / "
        + FormatBytes( FrameMemoryGetCapacity() ) );
      Platform::PlatformImGui( errors );
    }
  }


} // namespace Tac


