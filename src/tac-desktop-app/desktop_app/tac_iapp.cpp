#include "tac_iapp.h" // self-inc

namespace Tac
{
  static App* sInstance;

  App::App( const Config& config ) : mConfig( config ) { sInstance = this;  }
  auto App::GetConfig() const -> const Config&         { return mConfig; }
  auto App::GameState_Create() -> State                { return { TAC_NEW IState }; } // dummy state
  auto App::Instance() -> App*                         { return sInstance; }
} // namespace Tac

