#pragma once

#include "tac-dx/hlsl/backend/tac_hlsl_preprocess_bitfield.h"
#include "tac-dx/hlsl/backend/tac_hlsl_preprocess_fx.h"
#include "tac-dx/hlsl/backend/tac_hlsl_preprocess_includes.h"
#include "tac-dx/hlsl/backend/tac_hlsl_preprocess_padding.h"
#include "tac-dx/hlsl/backend/tac_hlsl_preprocess_register.h"
#include "tac-dx/hlsl/backend/tac_hlsl_preprocess_semantic.h"

namespace Tac::Render
{
  struct HLSLLinePreprocessors
  {
    HLSLLinePreprocessorRegister mRegister;
    HLSLLinePreprocessorIncludes mIncludes;
    HLSLLinePreprocessorPadding  mPadding;
    HLSLLinePreprocessorBitfield mBitfield;
    HLSLLinePreprocessorFx       mFx;
    HLSLLinePreprocessorSemantic mSemantic;
  };
} // namespace Tac::Render
