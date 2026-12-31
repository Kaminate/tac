#pragma once

#include "tac-engine-core/asset/tac_asset.h"
#include "tac-std-lib/containers/tac_optional.h"
#include "tac-std-lib/containers/tac_vector.h"
#include "tac-std-lib/containers/tac_span.h"
#include "tac-std-lib/memory/tac_memory.h"

namespace Tac::Render
{
  struct HLSLLinePreprocessor
  {
    struct Input
    {
      StringView mLine       {};
      int        mLineNumber {};
      StringView mName       {}; // for error messages
    };

    virtual auto Preprocess( Input, Errors& ) -> Optional< String > = 0;
  };

  struct HLSLLinePreprocessors;

  auto PreprocessFile( HLSLLinePreprocessors&, AssetPathStringView, Errors& ) -> String;
  auto PreprocessSource( HLSLLinePreprocessors&, StringView name, StringView source, Errors& ) -> String;

} // namespace Tac::Render

