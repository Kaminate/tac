#pragma once

#include "tac-std-lib/memory/tac_smart_ptr.h"

namespace Tac { struct StringView; struct Example; }
namespace Tac
{
  bool ExampleIndexValid( int );
  void ExampleRegistryPopulate();
  auto GetExampleIndex( const StringView ) -> int;
  auto GetExampleCount() -> int;
  auto GetExampleName( int ) -> const char*;
  auto CreateExample( int ) -> UniquePtr< Example >;
  
} // namespace Tac
