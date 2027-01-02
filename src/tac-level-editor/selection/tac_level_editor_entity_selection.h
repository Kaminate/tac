#pragma once

#include "tac-std-lib/math/tac_vector3.h"
#include "tac-std-lib/containers/tac_span.h"
#include "tac-std-lib/containers/tac_vector.h"
#include "tac-engine-core/settings/tac_settings_node.h"
#include "tac-ecs/tac_space_types.h"
#include "tac-ecs/tac_space.h"

namespace Tac
{
  struct SelectedEntities
  {
    static auto Iterate() -> Span< Entity* >;
    static void DeleteEntitiesCheck();
    static void DeleteEntities();
    static void AddToSelection( Entity* );
    static void Select( Entity* );
    static bool IsSelected( Entity* );
    static auto ComputeAveragePosition() -> v3;
    static bool empty();
    static void clear();
  };


} // namespace Tac

