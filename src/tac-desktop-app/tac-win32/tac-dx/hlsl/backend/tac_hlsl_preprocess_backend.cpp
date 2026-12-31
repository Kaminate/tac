#include "tac_hlsl_preprocess_backend.h" // self-inc

#include "tac-dx/hlsl/backend/tac_hlsl_preprocess_line_preprocessors.h"
#include "tac-std-lib/error/tac_error_handling.h"
#include "tac-std-lib/dataprocess/tac_text_parser.h"

namespace Tac::Render
{
  static auto PreprocessLine( HLSLLinePreprocessors& linePreprocessors,
                              HLSLLinePreprocessor::Input input,
                              Errors& errors ) -> Optional< String >
  {
    HLSLLinePreprocessor* lineProcessors[]
    {
      &linePreprocessors.mRegister,
      &linePreprocessors.mIncludes,
      &linePreprocessors.mPadding,
      &linePreprocessors.mBitfield,
      &linePreprocessors.mFx,
      &linePreprocessors.mSemantic,
    };

    for( HLSLLinePreprocessor* lineProcessor : lineProcessors )
    {
      TAC_DECL_RET( Optional< String > optNewLines{
        lineProcessor->Preprocess( input, errors ) } );
      if( optNewLines.HasValue() )
      {
        return optNewLines;
      }
    }

    return {};
  }

  auto PreprocessSource( HLSLLinePreprocessors& linePreprocessors,
                         StringView name,
                         StringView source,
                         Errors& errors ) -> String
  {
    String result;

    ParseData shaderParseData( source.data(), source.size() );
    int lineNumber{};
    while( shaderParseData.GetRemainingByteCount() )
    {
      lineNumber++;
      const StringView origLine { shaderParseData.EatRestOfLine() };
      const StringView code { origLine.substr( 0, origLine.find( "//" ) ) };
      const StringView comment { origLine.substr( code.size() ) };
      const HLSLLinePreprocessor::Input preprocessorInput
      {
        .mLine       { code },
        .mLineNumber { lineNumber },
        .mName       { name },
      };
      TAC_DECL_RET( Optional< String > optResult{
        PreprocessLine( linePreprocessors, preprocessorInput, errors ) } );

      String procLine { optResult.GetValueOr( code ) };
      String recursed;
      const bool isSame { ( StringView )procLine == code };
      if( !isSame )
      {
        // Recurse
        TAC_CALL_RET( recursed = PreprocessSource( linePreprocessors, name, procLine, errors ) );
        procLine = recursed;
      }

      result += procLine;
      result += comment;
      if( shaderParseData.GetRemainingByteCount() )
        result += '\n';
    }

    return result;
  }

  auto PreprocessFile( HLSLLinePreprocessors& linePreprocessors,
                       AssetPathStringView assetPath,
                       Errors& errors ) -> String
  {
    linePreprocessors.mIncludes.MarkIncluded( assetPath ); // so that its includes don't include it again
    const StringView fileName{ assetPath.GetFilename() };
    const StringView includeDir{ assetPath.substr( 0, assetPath.size() - fileName.size() ) };
    linePreprocessors.mIncludes.SetIncludeDir( includeDir );
    TAC_DECL_RET( const String source{ LoadAssetPath( assetPath, errors ) } );
    return PreprocessSource( linePreprocessors, assetPath, source, errors );
  }

}// namespace Tac::Render
