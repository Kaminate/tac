// This file deals with localizing to different languages
//
// The way localization works is that a string reference is
// used to refer to phrase in any given language.
//
// The codepoints in a phrase are encoded into a utf-8 string

#pragma once

#include "tac-std-lib/tac_ints.h"
#include "tac-std-lib/containers/tac_vector.h"
#include "tac-std-lib/error/tac_error_handling.h"
#include "tac-std-lib/filesystem/tac_filesystem.h"
#include "tac-std-lib/string/tac_string_view.h"
#include "tac-std-lib/string/tac_codepoint.h"

namespace Tac
{
  enum class Language : u32
  {
    Arabic,
    Chinese,
    English,
    Japanese,
    Korean,
    Russian,
    Spanish,
    Count
  };

  auto LanguageToStr( Language ) -> StringView;
  auto GetLanguage( StringView ) -> Language;
  void LanguageDebugImgui( StringView name, Language* );

  auto UTF8ToCodepointString( StringView ) -> CodepointString;
  auto UTF8ToCodepointView( StringView ) -> CodepointView;
  auto CodepointsToUTF8( CodepointView ) -> StringView;

  auto LocalizationGetString( Language, StringView ) -> CodepointView;
  void LocalizationLoad( const UTF8Path&, Errors& );
  void LocalizationUnload();
  void LocalizationDebugImgui();
} // namespace Tac
