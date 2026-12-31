#include "tac_hlsl_preprocess.h" // self-inc

#include "tac-dx/hlsl/tac_hlsl_preprocess.h"
#include "tac-dx/hlsl/backend/tac_hlsl_preprocess_backend.h"
#include "tac-dx/hlsl/backend/tac_hlsl_preprocess_line_preprocessors.h"
#include "tac-std-lib/error/tac_error_handling.h"

namespace Tac::Render
{
  auto HLSLPreprocessor::ProcessFiles( Vector< AssetPathString > assetPaths, Errors& errors ) -> String
  {
    HLSLLinePreprocessors linePreprocessors;
    String result;
    for( const AssetPathString& assetPath : assetPaths )
    {
      TAC_CALL_RET( result += PreprocessFile( linePreprocessors, assetPath, errors ) );
      result += "\n";
    }

    return result;
  }

  auto HLSLPreprocessor::ProcessInlineHlsl( StringView hlsl, Errors& errors ) -> String
  {
    const IDevice* device{ RenderApi::GetRenderDevice() };
    HLSLLinePreprocessors linePreprocessors;
    linePreprocessors.mIncludes.SetIncludeDir( device->GetInfo().mProgramAttribs.mDir );
    return PreprocessSource( linePreprocessors, "<inline hlsl>", hlsl, errors );
  }
} // namespace Tac::Render

