#include "tac_localization.h" // self-inc

#include "tac-std-lib/containers/tac_map.h"
#include "tac-std-lib/error/tac_error_handling.h"
#include "tac-engine-core/framememory/tac_frame_memory.h"
#include "tac-std-lib/dataprocess/tac_text_parser.h"
#include "tac-std-lib/filesystem/tac_filesystem.h"


namespace Tac
{
  using LanguageMap = Map< Language, String >; // utf-8

  struct LocalizedString
  {
    String      mReference;
    LanguageMap mLanguageMap;
  };

  using LocalizedStrings = Vector< LocalizedString >;
  using Languages = String[ ( int )Language::Count ];

  static LocalizedStrings sLocalizedStrings;

  static const Languages kLanguages
  {
    "Arabic",
    "Chinese",
    "English",
    "Japanese",
    "Korean",
    "Russian",
    "Spanish",
  };

  static void LoadLanguageMapEntry( LanguageMap* languageMap, ParseData& parseData )
  {
    const StringView word{ parseData.EatWord() };
    const Language language{ GetLanguage( word ) };
    TAC_ASSERT( language != Language::Count );
    parseData.EatWhitespace();
    const StringView utf8String{ parseData.EatRestOfLine() };
    TAC_ASSERT( !utf8String.empty() );

    ( *languageMap )[ language ] = utf8String;
  }

  static bool LoadLocalizedString( LocalizedString* localizedString, ParseData& parseData )
  {
    const StringView reference { parseData.EatRestOfLine() };
    if( reference.empty() )
      return false;

    LanguageMap languageMap;
    while( !parseData.EatWhitespace() && parseData.GetRemainingByteCount() )
      LoadLanguageMapEntry( &languageMap, parseData );

    *localizedString = LocalizedString
    {
      .mReference   { reference },
      .mLanguageMap { languageMap },
    };
    return true;
  }

  static auto FindLocalizedString( StringView reference ) -> LocalizedString*
  {
    for( LocalizedString& str : sLocalizedStrings )
      if( ( StringView )str.mReference == reference )
        return &str;
    return nullptr;
  }

  //===--- Converter ---===//

  struct Converter
  {
    Converter( StringView stringView );
    auto Extract() -> Codepoint;
  private:
    char        GetNextByte();

    const char* mBegin {};
    const char* mEnd   {};
  };

  Converter::Converter( StringView stringView )
  {
    mBegin = stringView.begin();
    mEnd = stringView.end();
  }

  auto Converter::Extract() -> Codepoint
  {
    const char b0 { GetNextByte() };
    if( !b0 )
      return 0;

    if( ( b0 & 0b10000000 ) == 0 )
      return ( 0b01111111 & b0 ) << 0;

    const char b1 { GetNextByte() };
    if( !b1 )
      return 0;

    if( ( b0 & 0b00100000 ) == 0 )
      return
        ( ( 0b00111111 & b1 ) << 0 ) |
        ( ( 0b00011111 & b0 ) << 6 );

    const char b2 { GetNextByte() };
    if( !b2 )
      return 0;

    if( ( b0 & 0b00010000 ) == 0 )
      return
        ( ( 0b00111111 & b2 ) << 0 ) |
        ( ( 0b00111111 & b1 ) << 6 ) |
        ( ( 0b00001111 & b0 ) << 12 );

    const char b3 { GetNextByte() };
    if( !b3 )
      return 0;

    return
      ( ( 0b00111111 & b3 ) << 0 ) |
      ( ( 0b00111111 & b2 ) << 6 ) |
      ( ( 0b00111111 & b1 ) << 12 ) |
      ( ( 0b00000111 & b0 ) << 18 );
  }

  char Converter::GetNextByte()
  {
    return mBegin < mEnd ? *mBegin++ : 0;
  }
}

auto Tac::LanguageToStr( Language language ) -> StringView
{
  return kLanguages[ ( int )language ];
}

auto Tac::GetLanguage( StringView str ) -> Language
  {
    for( int i{}; i < ( int )Language::Count; ++i )
      if( ( StringView )kLanguages[ i ] == str )
        return ( Language )i;
    return Language::Count;
  }

auto Tac::UTF8ToCodepointString( StringView stringView ) -> CodepointString
{
  CodepointString codepoints;
  Converter converter( stringView );
  while( Codepoint codepoint { converter.Extract() } )
    codepoints.push_back( codepoint );
  return codepoints;
}

auto Tac::UTF8ToCodepointView( StringView stringView ) -> CodepointView
{
  Codepoint* codepoints{
    ( Codepoint* )FrameMemoryAllocate( sizeof( Codepoint ) * stringView.size() ) };
  int n{};
  Converter converter( stringView );
  while( Codepoint codepoint{ converter.Extract() } )
    codepoints[ n++ ] = codepoint;

  return { codepoints, n };
}

auto Tac::CodepointsToUTF8( CodepointView codepointView ) -> StringView
{
  auto str{ ( char* )FrameMemoryAllocate( codepointView.size() * sizeof( Codepoint ) ) };
  int len{};

  for( Codepoint codepoint : codepointView )
    len += EncodeUTF8( codepoint, str + len );

  return { str, len };
}

auto Tac::LocalizationGetString( Language language, StringView reference ) -> CodepointView
{
  LocalizedString* str{ FindLocalizedString( reference ) };
  if( !str )
    return {};

  auto it{ str->mLanguageMap.Find( language ) };
  TAC_ASSERT( it != str->mLanguageMap.end() );

  auto& [_, utf8String] {*it};
  return UTF8ToCodepointView( utf8String );
}

void Tac::LocalizationLoad( const UTF8Path& path, Errors& errors )
{
  TAC_DECL( const String str{ path.LoadFilePath( errors ) }  );
  ParseData parseData( str.data(), str.size() );
  LocalizedString localizedString;
  while( LoadLocalizedString( &localizedString, parseData ) )
    sLocalizedStrings.push_back( localizedString );
}

void Tac::LocalizationUnload()
{
  sLocalizedStrings = {};
}

void Tac::LocalizationDebugImgui()
{
  //if( !ImGui::CollapsingHeader( "Localization" ) )
  //  return;
  //ImGui::Indent();
  //OnDestruct( ImGui::Unindent() );
  //for( auto & localizedStrings : mLocalizedStrings )
  //{
  //  if( !ImGui::CollapsingHeader( localizedStrings.mReference.c_str() ) )
  //    continue;
  //  ImGui::Indent();
  //  OnDestruct( ImGui::Unindent() );
  //  for( auto kvp : localizedStrings.mLanguageMap )
  //  {
  //    auto language = kvp.first;
  //    auto& languageStr = LanguageToStr( language );
  //    auto& utf8String = kvp.second;
  //    if( !ImGui::CollapsingHeader( languageStr.c_str() ) )
  //      continue;
  //    ImGui::Indent();
  //    OnDestruct( ImGui::Unindent() );
  //    ImGui::InputText( "", utf8String );
  //  }
  //}
}

void Tac::LanguageDebugImgui( StringView, Language* )
{
  //auto currentItem = ( int )( *language );
  //auto itemGetter = []( void* data, int idx, const char** outText )
  //{
  //  UnusedParameter( data );
  //  *outText = LanguageToStr( ( Language )idx ).c_str();
  //  return true;
  //};
  //if( !ImGui::Combo( name.c_str(), &currentItem, itemGetter, nullptr, ( int )Language::Count ) )
  //  return;
  //*language = ( Language )currentItem;
}

