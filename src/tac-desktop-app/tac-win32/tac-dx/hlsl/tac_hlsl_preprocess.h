#pragma once

#include "tac-std-lib/string/tac_string.h"
#include "tac-engine-core/asset/tac_asset.h"
#include "tac-std-lib/error/tac_error_handling.h"
#include "tac-rhi/render3/tac_render_api.h"

namespace Tac::Render
{
  struct HLSLPreprocessor
  {
    static auto ProcessFiles( Vector< AssetPathString >, Errors& ) -> String;
    static auto ProcessInlineHlsl( StringView, Errors& ) -> String;
  };
} // namespace Tac::Render

