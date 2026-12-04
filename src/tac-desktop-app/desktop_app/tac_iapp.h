#pragma once

#include "tac-std-lib/string/tac_string.h"              // String
#include "tac-std-lib/error/tac_error_handling.h"       // Errors
#include "tac-std-lib/memory/tac_smart_ptr.h"           // UniquePtr
#include "tac-engine-core/shell/tac_shell_time.h"       // GameTime, RealTime
#include "tac-engine-core/settings/tac_settings_node.h" // SettingsNode

namespace Tac
{
  struct App
  {
    // rename to renderstate?
    struct IState
    {
      virtual ~IState() = default;

      GameFrame mFrameIndex {};
      GameTime  mGameTime   {};
    };

    struct Config
    {
      String mName        { "Tac" };
      String mStudioName  { "Sleeping Studio" };
      bool   mPacesItself {}; // App waits on the present of its own swap chain
    };

    struct RenderParams
    {
      IState*  mOldState    {};
      IState*  mNewState    {};
      float    mT           {}; // [ 0, 1 ]
      GameTime mGameTime    {}; // = Lerp( old GameTime, new GameTime, t )
    };

    using State = UniquePtr< IState >;

    App( const Config& );
    virtual ~App() = default;

    virtual void Init( Errors& ){};
    virtual void Update( Errors& ){};
    virtual void Render( RenderParams, Errors& ){};
    //virtual void Present( Errors& ){};
    virtual void Uninit( Errors& ){};
    virtual auto GameState_Create() -> State;
    virtual void GameState_Update( IState* ) {} // should be called like, sync render state

    auto GetConfig() const -> const Config&;

    static auto Create() -> App*;
    static auto Instance() -> App*;

  protected:
    Config mConfig{};
  };
} // namespace Tac

