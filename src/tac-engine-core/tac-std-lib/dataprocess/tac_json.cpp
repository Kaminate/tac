#include "tac_json.h" // self-inc

#include "tac-std-lib/memory/tac_memory.h"
#include "tac-std-lib/error/tac_error_handling.h"
#include "tac-std-lib/dataprocess/tac_text_parser.h"
#include "tac-std-lib/string/tac_string_view.h"
#include "tac-std-lib/string/tac_codepoint.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h"

#include <algorithm> // std::sort
#include <cmath> // std::isfinite

namespace Tac
{
  // Wraps the string in quotes, escaping " \ and control characters
  static auto Quote( StringView s ) -> String
  {
    const char* hexDigits{ "0123456789abcdef" };
    String result;
    result.reserve( s.size() + 2 );
    result += '\"';
    for( const char c : s )
    {
      switch( c )
      {
        case '\"': result += "\\\""; break;
        case '\\': result += "\\\\"; break;
        case '\b': result += "\\b";  break;
        case '\f': result += "\\f";  break;
        case '\n': result += "\\n";  break;
        case '\r': result += "\\r";  break;
        case '\t': result += "\\t";  break;
        default:
        {
          const unsigned char u{ ( unsigned char )c };
          if( u < 0x20 ) // Other control characters as \u00XX. Non-ASCII UTF-8 bytes pass through
          {
            result += "\\u00";
            result += hexDigits[ u >> 4 ];
            result += hexDigits[ u & 0xf ];
          }
          else
          {
            result += c;
          }
        } break;
      }
    }
    result += '\"';
    return result;
  }

  // Appends where the parser is, ie "Expected ] (line 3, column 7)"
  static auto At( const ParseData* parseData, const StringView msg ) -> String
  {
    return String() + msg
      + " (line " + ToString( parseData->GetPosLineNumber() )
      + ", column " + ToString( parseData->GetPosColumnNumber() ) + ")";
  }

  static auto HexDigitValue( const char c ) -> int
  {
    if( c >= '0' && c <= '9' ) return c - '0';
    if( c >= 'a' && c <= 'f' ) return c - 'a' + 10;
    if( c >= 'A' && c <= 'F' ) return c - 'A' + 10;
    return -1;
  }

  // Parses the 4 hex digits after \u
  static auto ParseHex4( ParseData* parseData, Errors& errors ) -> unsigned
  {
    const char* hex{ parseData->EatBytes( 4 ) };
    TAC_RAISE_ERROR_IF_RETURN( !hex, At( parseData, "\\u escape needs 4 hex digits" ) );
    unsigned result{};
    for( int i{}; i < 4; ++i )
    {
      const int digit{ HexDigitValue( hex[ i ] ) };
      TAC_RAISE_ERROR_IF_RETURN( digit == -1, At( parseData, "\\u escape has an invalid hex digit" ) );
      result = result * 16 + ( unsigned )digit;
    }
    return result;
  }

  // Parses the \uXXXX escape (the \u is already eaten), including a \uXXXX\uXXXX surrogate pair
  static auto ParseUnicodeEscape( ParseData* parseData, Errors& errors ) -> Codepoint
  {
    TAC_DECL_RET( const u32 high{ ParseHex4( parseData, errors ) } );
    const bool isHighSurrogate{ high >= 0xd800 && high <= 0xdbff };
    const bool isLowSurrogate{ high >= 0xdc00 && high <= 0xdfff };
    TAC_RAISE_ERROR_IF_RETURN( isLowSurrogate,
                               At( parseData, "\\u escape has a low surrogate without a high surrogate" ) );
    if( !isHighSurrogate )
      return high;

    TAC_RAISE_ERROR_IF_RETURN( !parseData->EatStringExpected( "\\u" ),
                               At( parseData, "\\u escape has a high surrogate without a low surrogate" ) );
    TAC_DECL_RET( const u32 low{ ParseHex4( parseData, errors ) } );
    TAC_RAISE_ERROR_IF_RETURN( low < 0xdc00 || low > 0xdfff,
                               At( parseData, "\\u escape has a high surrogate without a low surrogate" ) );
    return 0x10000 + ( ( high - 0xd800 ) << 10 ) + ( low - 0xdc00 );
  }

  static void ParseObject( Json* json, ParseData* parseData, Errors& errors );

  static void ParseArray( Json* json, ParseData* parseData, Errors& errors );

  // Parses a quoted string, unescaping it
  static auto ParseQuotedString( ParseData* parseData, Errors& errors ) -> String
  {
    const char* openQuote{ parseData->EatByte() };
    TAC_RAISE_ERROR_IF_RETURN( !openQuote || *openQuote != '\"', At( parseData, "string does not begin with quote" ) );
    String result;
    for( ;; )
    {
      const char* c{ parseData->EatByte() };
      TAC_RAISE_ERROR_IF_RETURN( !c, At( parseData, "string does not end with quote" ) );
      if( *c == '\"' )
        return result;

      if( *c != '\\' )
      {
        result += *c;
        continue;
      }

      const char* escaped{ parseData->EatByte() };
      TAC_RAISE_ERROR_IF_RETURN( !escaped, At( parseData, "string does not end with quote" ) );
      switch( *escaped )
      {
        case '\"': result += '\"'; break;
        case '\\': result += '\\'; break;
        case '/':  result += '/';  break;
        case 'b':  result += '\b'; break;
        case 'f':  result += '\f'; break;
        case 'n':  result += '\n'; break;
        case 'r':  result += '\r'; break;
        case 't':  result += '\t'; break;
        case 'u':
        {
          TAC_DECL_RET( const Codepoint codepoint{ ParseUnicodeEscape( parseData, errors ) } );
          char bytes[ 4 ];
          result += StringView( bytes, EncodeUTF8( codepoint, bytes ) );
        } break;
        default:   TAC_RAISE_ERROR_RETURN( At( parseData, String() + "invalid escape \\" + *escaped + " in string" ) );
      }
    }
  }

  static void ParseUnknownType( Json* json, ParseData* parseData, Errors& errors )
  {
    json->Clear();
    parseData->EatWhitespace();
    const char* b { parseData->PeekByte() };
    TAC_RAISE_ERROR_IF( !b, At( parseData, "Nothing to parse!" ) );

    const char c { *b };
    if( c == '{' )
    {
      ParseObject( json, parseData, errors );
    }
    else if( c == '[' )
    {
      ParseArray( json, parseData, errors );
    }
    else if( c == '\"' )
    {
      TAC_DECL( const String s{ ParseQuotedString( parseData, errors ) } );
      json->SetString( s );
    }
    else if( ( c >= '0' && c <= '9' ) || c == '-' || c == '.' )
    {
      const Optional< double > d{ parseData->EatDouble() };
      TAC_RAISE_ERROR_IF( !d.HasValue(), At( parseData, "Failed to parse number" ) );
      json->SetNumber( d.GetValue() );
    }
    else if( c == 'n' )
    {
      if( !parseData->EatStringExpected( "null" ) )
        TAC_RAISE_ERROR( At( parseData, "Failed parsing null" ) );
      json->mType = JsonType::Null;
    }
    else if( c == 't' )
    {
      const StringView str{ "true" };
      if( !parseData->EatStringExpected( str ) )
        TAC_RAISE_ERROR( At( parseData, "encountered t but no true" ) );
      json->SetBool( true );
    }
    else if( c == 'f' )
    {
      const StringView str{ "false" };
      if( !parseData->EatStringExpected( str ) )
        TAC_RAISE_ERROR( At( parseData, "encountered f but no false" ) );
      json->SetBool( false );
    }
    else if( parseData->PeekStringExpected( "//" ) )
    {
      parseData->EatRestOfLine();
      ParseUnknownType( json, parseData, errors );
    }
    else
    {
      const String errorMsg{ String( "Unexpected character: " ) + c };
      TAC_RAISE_ERROR( At( parseData, errorMsg ) );
    }
  }

  static void ParseObject( Json* json, ParseData* parseData, Errors& errors )
  {
    json->mType = JsonType::Object;
    parseData->EatWhitespace();
    if( !parseData->EatStringExpected( "{" ) )
      TAC_RAISE_ERROR( At( parseData, "Expected {" ) );

    for( ;; )
    {
      parseData->EatWhitespace();
      if( parseData->EatStringExpected( "}" ) )
        break;

      if( parseData->EatStringExpected( "," ) )
        continue;

      if( parseData->EatStringExpected( "//" ) )
      {
        parseData->EatRestOfLine();
        continue;
      }

      TAC_DECL( const String key{ ParseQuotedString( parseData, errors ) } );
      TAC_RAISE_ERROR_IF( key.empty(), At( parseData, "object key cannot be empty" ) );
      parseData->EatWhitespace();
      if( !parseData->EatStringExpected( ":" ) )
        TAC_RAISE_ERROR( At( parseData, "Missing : after json key" ) );
      TAC_CALL( ParseUnknownType( &json->GetChild( key ), parseData, errors ) );
    }
  }

  static void ParseArray( Json* json, ParseData* parseData, Errors& errors )
  {
    json->mType = JsonType::Array;
    parseData->EatWhitespace();
    if( !parseData->EatStringExpected( "[" ) )
      TAC_RAISE_ERROR( At( parseData, "Expected [" ) );
    for( ;; )
    {
      parseData->EatWhitespace();

      TAC_RAISE_ERROR_IF( !parseData->GetRemainingByteCount(), At( parseData, "Expected ]" ) );

      if( parseData->EatStringExpected( "]" ) )
        break;

      if( parseData->EatStringExpected( "," ) )
        continue;

      // Handle comments
      if( parseData->EatStringExpected( "//" ) )
      {
        parseData->EatRestOfLine();
        continue;
      }

      TAC_CALL( ParseUnknownType( json->AddChild(), parseData, errors ) );
    }
  }

  static auto Tab( const Indentation* indentation, int tabCount ) -> String
  {
    const Indentation defaultIndentation;
    indentation = indentation ? indentation : &defaultIndentation;
    String tab { indentation->mConvertTabsToSpaces ? String( indentation->mSpacesPerTab, ' ' ) : String( "\t" ) };
    String result;
    for( int i{}; i < tabCount; ++i )
      result += tab;
    return result;
  }

  Json::Json( const Json& json )
  {
    mType = json.mType;
    mString = json.mString;
    mNumber = json.mNumber;
    mBoolean = json.mBoolean;

    for( const auto& [childKey, childJson] : json.mObjectChildrenMap )
      GetChild( childKey ) = *childJson;

    for( const Json* child : json.mArrayElements )
      *AddChild() = *child;
  }

  Json::Json( String v )                      { SetString( v ); }
  Json::Json( const char* v )                 { SetString( v ); }
  Json::Json( StringView v )                  { SetString( v ); }
  Json::Json( JsonNumber v )                  { SetNumber( v ); }
  Json::Json( bool v )                        { SetBool( v ); }
  Json::Json()                                { SetNull(); }
  Json::Json( Json&& json ) noexcept          { Swap( json ); };
  Json::~Json()                               { Clear(); }
  void Json::SetNull()                        { Clear(); mType = JsonType::Null; }
  void Json::SetNumber( JsonNumber number )
  {
    TAC_ASSERT_MSG( std::isfinite( number ), "JSON can't represent NaN or infinity" );
    Clear();
    mType = JsonType::Number;
    mNumber = number;
  }
  void Json::SetBool( bool b )                { Clear(); mType = JsonType::Bool; mBoolean = b; }
  void Json::SetString( StringView str )
  {
    String copy{ str };
    Clear();
    mType = JsonType::String;
    mString = move( copy );
  }
  void Json::Clear()
  {
    for( auto& [_, json] : mObjectChildrenMap )
      TAC_DELETE json;

    mObjectChildrenMap.clear();

    for( Json* element : mArrayElements )
      TAC_DELETE element;
    mArrayElements.clear();
  }
  auto Json::Stringify( const Indentation* indentation, int tabCount ) const -> String
  {
    int iChild {};
    String result;
    const auto GetSeparator{ [ & ]( int childCount ) { return iChild++ != childCount - 1 ? "," : ""; } };
    switch( mType )
    {
      case JsonType::String:
      {
        result = Quote( mString );
      } break;
      case JsonType::Number:
      {
        result = ToString( mNumber );
      } break;
      case JsonType::Null:
      {
        result = "null";
      } break;
      case JsonType::Bool:
      {
        result = mBoolean ? "true" : "false";
      } break;
      case JsonType::Object:
      {
        result += Tab( indentation, tabCount ) + "{\n";
        tabCount++;

        // Map order is unspecified, so sort the keys to keep saved files stable
        Vector< const String* > childKeys;
        for( const auto& [childKey, _] : mObjectChildrenMap )
          childKeys.push_back( &childKey );
        std::sort( childKeys.begin(), childKeys.end(),
                   []( const String* a, const String* b ) { return *a < *b; } );

        for( const String* childKey : childKeys )
        {
          const Json* childValue{ FindChild( *childKey ) };
          result += Tab( indentation, tabCount ) + Quote( *childKey ) + ":";
          result += ( childValue->mType == JsonType::Array ||
                      childValue->mType == JsonType::Object ) ? "\n" : " ";
          result += childValue->Stringify( indentation, tabCount );
          result += GetSeparator( ( int )mObjectChildrenMap.size() );
          result += "\n";
        }
        tabCount--;
        result += Tab( indentation, tabCount ) + "}";
      } break;
      case JsonType::Array:
      {
        result += Tab( indentation, tabCount ) + "[\n";
        tabCount++;
        for( Json* element : mArrayElements )
        {
          if( !( element->mType == JsonType::Array || element->mType == JsonType::Object ) )
            result += Tab( indentation, tabCount );
          result +=
            element->Stringify( indentation, tabCount ) +
            GetSeparator( ( int )mArrayElements.size() ) +
            "\n";
        }
        tabCount--;
        result += Tab( indentation, tabCount ) + "]";
      } break;
    }
    return result;
  }
  void Json::Swap( Json& json ) noexcept
  {
    Tac::Swap( mObjectChildrenMap, json.mObjectChildrenMap );
    Tac::Swap( mArrayElements, json.mArrayElements );
    Tac::Swap( mString, json.mString );
    Tac::Swap( mNumber, json.mNumber );
    Tac::Swap( mBoolean, json.mBoolean );
    Tac::Swap( mType, json.mType );
  };
  auto Json::FindChild( StringView key ) const -> const Json*
  {
    auto it{ mObjectChildrenMap.Find( key ) };
    return it == mObjectChildrenMap.end() ? nullptr : it->second;
  }

  auto Json::FindChild( StringView key ) dynmc -> dynmc Json*
  {
    auto it{ mObjectChildrenMap.Find( key ) };
    return it == mObjectChildrenMap.end() ? nullptr : it->second;
  }

  auto Json::GetChild( StringView key ) -> Json&
  {
    if( Json* child{ mObjectChildrenMap[ key ] } )
      return *child;

    auto child { TAC_NEW Json };
    child->mType = JsonType::Null;

    mObjectChildrenMap[ key ] = child;
    mType = JsonType::Object;
    return *child;
  }

  void Json::AddChild( const Json& json )
  {
    Json* child { AddChild() };
    *child = json;
  }

  auto Json::AddChild() -> Json*
  {
    mType = JsonType::Array;
    auto child { TAC_NEW Json };
    mArrayElements.push_back( child );
    return child;
  }

  bool Json::HasChild( StringView key )
  {
    return mObjectChildrenMap.contains( key );
  }

  auto Json::AddChild( StringView key ) -> Json*
  {
    mType = JsonType::Object;
    TAC_DELETE mObjectChildrenMap[ key ];
    return mObjectChildrenMap[ key ] = TAC_NEW Json;
  }

  auto Json::operator[]( StringView key ) -> Json&        { return GetChild( key ); }
  auto Json::operator[]( const char* key ) -> Json&       { return GetChild( key ); }
  auto Json::operator[]( int i ) -> Json&
  {
    mType = JsonType::Array;

    while( mArrayElements.size() <= i )
      AddChild();

    return *mArrayElements[ i ];
  }
  auto Json::operator = ( const Json& json ) -> Json&     { Json copy( json ); Swap( copy ); return *this; }
  auto Json::operator = ( Json&& json ) noexcept -> Json& { Json copy( move( json ) ); Swap( copy ); return *this; }
  auto Json::operator = ( StringView v ) -> Json&         { SetString( v ); return *this; }
  auto Json::operator = ( const char* v ) -> Json&        { SetString( v ); return *this; }
  auto Json::operator = ( JsonNumber v ) -> Json&         { SetNumber( v ); return *this; }
  auto Json::operator = ( int v ) -> Json&                { SetNumber( ( JsonNumber )v ); return *this; }
  auto Json::operator = ( bool v ) -> Json&               { SetBool( v ); return *this; }

  Json Json::Parse( const char* bytes, int byteCount, Errors& errors )
  {
    return Parse( StringView( bytes, byteCount ), errors );
  }

  Json Json::Parse( StringView s, Errors& errors )
  {
    ParseData parseData( s.data(), s.size() );

    Json json;
    ParseUnknownType( &json, &parseData, errors );

    return json;
  }

} // namespace Tac
