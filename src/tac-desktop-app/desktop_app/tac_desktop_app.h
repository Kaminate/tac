#pragma once

#include "tac-std-lib/error/tac_error_handling.h"

namespace Tac
{
  struct DesktopApp
  {
    static void Init( Errors& );
    static void Run( Errors& ); // Runs until the app closes or an error occurs
    static void Uninit( Errors& );
    static void DebugImGui( Errors& );
  };

} // namespace Tac

