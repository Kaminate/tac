#pragma once

#include "tac-rhi/render3/tac_render_api.h"
#include "tac-engine-core/asset/tac_asset.h"
#include "tac-std-lib/error/tac_error_handling.h"
#include "tac-std-lib/string/tac_string_identifier.h"
#include "tac-std-lib/containers/tac_map.h"

namespace Tac
{
  struct TextureAssetManager
  {
    enum class LoadState { kNotRequested, kLoading, kLoaded, kFailed };

    static void Init( Errors& );
    static auto GetTextureSize( AssetPathStringView, Errors& ) -> v3i;
    static auto GetTexture( AssetPathStringView, Errors& ) -> Render::TextureHandle;
    static auto GetBindlessIndex( AssetPathStringView, Errors& ) -> int; // 0 is unknown.png
    static auto GetLoadState( AssetPathStringView ) -> LoadState;
  };
}

