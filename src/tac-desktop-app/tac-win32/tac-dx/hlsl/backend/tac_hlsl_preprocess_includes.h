#pragma once

#include "tac_hlsl_preprocess_backend.h"

namespace Tac::Render
{
  struct HLSLLinePreprocessorIncludes : public HLSLLinePreprocessor
  {
    auto Preprocess( Input, Errors& ) -> Optional< String > override ;
    void MarkIncluded( AssetPathStringView );
    void SetIncludeDir( StringView ); // ie: "assets/hlsl/"

  private:
    auto IncludeFile( AssetPathStringView , Errors& ) -> String;
    bool IsIncluded( AssetPathString ) const;

    Vector< AssetPathString > mIncluded;
    String                    mIncludeDir;
  };
}


