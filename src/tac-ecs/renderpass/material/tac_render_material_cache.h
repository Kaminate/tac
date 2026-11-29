#pragma once

#include "tac-ecs/renderpass/material/tac_render_material.h"


namespace Tac::Render
{
  struct RenderMaterialCache
  {
    auto Find( const Material* ) -> RenderMaterial*;
    void            Clear();

    Vector< RenderMaterial > mRenderMaterials;
  };
}
