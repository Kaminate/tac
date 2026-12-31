#include "tac_hlsl_preprocess_includes.h" // self-inc

#include "tac-std-lib/string/tac_string.h" // String
#include "tac-std-lib/error/tac_error_handling.h" // TAC_CALL_RET
#include "tac-std-lib/dataprocess/tac_text_parser.h" // ParseData
#include "tac-engine-core/asset/tac_asset.h" // LoadAssetPath

namespace Tac::Render
{
  auto HLSLLinePreprocessorIncludes::IncludeFile( AssetPathStringView path,
                                                                Errors& errors ) -> String
  {
    if( IsIncluded( path ) )
      return {};

    MarkIncluded( path );

    TAC_DECL_RET( const String includeSource { LoadAssetPath( path, errors ) } );

    String result;
    result += "//===----- (begin include " + path + ") -----===//\n";
    result += includeSource;
    result += "\n//===----- (end include " + path + ") -----===//\n";
    return result;
  }

  void HLSLLinePreprocessorIncludes::MarkIncluded( AssetPathStringView path )
  {
    mIncluded.push_back( path );
  }

  void HLSLLinePreprocessorIncludes::SetIncludeDir( StringView dir )
  {
    mIncludeDir = dir;
  }

  bool HLSLLinePreprocessorIncludes::IsIncluded( AssetPathString s ) const
  {
    for( AssetPathStringView includedPath : mIncluded )
      if( ( StringView )includedPath == ( StringView )s )
        return true;
    return false;
  }

  auto HLSLLinePreprocessorIncludes::Preprocess( Input input, Errors& errors ) -> Optional< String >
  {
    const StringView line{ input.mLine };
    ParseData lineParseData( line.data(), line.size() );
    lineParseData.EatWhitespace();

    if( lineParseData.EatStringExpected( "#pragma once" ) )
      return String();

    if( !lineParseData.EatStringExpected( "#include" ) )
      return {};

    lineParseData.EatUntilCharIsPrev( '\"' );
    const char* includeBegin { lineParseData.GetPos() };
    lineParseData.EatUntilCharIsNext( '\"' );
    const char* includeEnd { lineParseData.GetPos() };
    const StringView includeName( includeBegin, includeEnd );
    const AssetPathString assetPath { String() + mIncludeDir + includeName };

    TAC_ASSERT( Exists( assetPath ) );

    if( IsIncluded( assetPath ) )
      return String();

    String result;
    TAC_CALL_RET( result += IncludeFile( assetPath, errors ) );

    // Including a ".hlsli" file automatically also includes the ".hlsl" file
    if( includeName.ends_with( ".hlsli" ) )
    {
      AssetPathString hlslPath { assetPath };
      hlslPath.replace( ".hlsli", ".hlsl" );

      if( Exists( hlslPath ) && !IsIncluded( hlslPath ) )
        TAC_CALL_RET( result += IncludeFile( hlslPath, errors ) );
    }

    TAC_RAISE_ERROR_IF_RETURN( result.empty(), "failed to open include file " + includeName );

    return result;
  }
} // namespace Tac::Render



