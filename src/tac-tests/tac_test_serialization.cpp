#include "tac_tests.h"

#include "tac-std-lib/dataprocess/tac_json.h"
#include "tac-std-lib/dataprocess/tac_serialization.h"
#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/error/tac_error_handling.h"

void Tac::StreamUnitTest()
{
  WriteStream writeStream;
  writeStream.WriteBytes( nullptr, 0 );
  writeStream.Write( 42 );
  writeStream.WriteBytes( nullptr, 0 );
  writeStream.Write( 7 );
  TAC_ASSERT( writeStream.Size() == 2 * sizeof( int ) );

  ReadStream readStream
  {
    .mBytes { ( const char* )writeStream.Data(), writeStream.Size() },
  };

  Errors errors;
  readStream.ReadBytes( nullptr, 0, errors );
  TAC_ASSERT( readStream.Read< int >( errors ) == 42 );
  TAC_ASSERT( readStream.Read< int >( errors ) == 7 );
  readStream.ReadBytes( nullptr, 0, errors ); // At the end
  TAC_ASSERT( !errors );

  // Reading past the end is an error, not an assert
  readStream.Read< int >( errors );
  TAC_ASSERT( errors );
}

void Tac::JsonStringUnitTest()
{
  // Strings that need escaping survive a Stringify/Parse round trip, in values and keys
  {
    const StringView tricky{ "say \"hi\" C:\\dir\\ \n\t\r\b\f \x01 \xc3\xa9 /" };
    Json json;
    json[ "value" ] = tricky;
    json[ "key \"with\" \\quotes" ] = "x";

    Errors errors;
    Json parsed{ Json::Parse( json.Stringify(), errors ) };
    TAC_ASSERT( !errors );
    TAC_ASSERT( StringView( parsed[ "value" ].mString ) == tricky );
    TAC_ASSERT( parsed[ "key \"with\" \\quotes" ].mString == "x" );
  }

  // Every escape the spec allows, including a surrogate pair
  {
    Errors errors;
    Json parsed{ Json::Parse( R"({ "a": "\"\\\/\b\f\n\r\t\u00e9\ud83d\ude00" })", errors ) };
    TAC_ASSERT( !errors );
    TAC_ASSERT( parsed[ "a" ].mString == "\"\\/\b\f\n\r\t\xc3\xa9\xf0\x9f\x98\x80" );
  }

  // Malformed strings are errors
  for( const char* bad : { R"({ "a": "\q" })",          // unknown escape
                           R"({ "a": "\u12" })",        // short \u
                           R"({ "a": "\ude00" })",      // low surrogate alone
                           R"({ "a": "\ud83d" })",      // high surrogate alone
                           R"({ "a": "unterminated )" } )
  {
    Errors errors;
    const Json parsed{ Json::Parse( bad, errors ) };
    TAC_ASSERT( errors );
  }
}

void Tac::JsonUnitTest()
{
  // Setting a value on an object or array removes its old children
  {
    Json json;
    json[ "a" ][ "b" ] = 1;
    json[ "a" ] = "x";
    TAC_ASSERT( json[ "a" ].mType == JsonType::String );
    TAC_ASSERT( json[ "a" ].mObjectChildrenMap.empty() );

    json[ "c" ][ 0 ] = 1;
    json[ "c" ] = 2;
    TAC_ASSERT( json[ "c" ].mArrayElements.empty() );
  }

  // Setting a node to a string that lives in its own child
  {
    Json json;
    json[ "a" ][ "b" ] = "inner";
    Json& a{ json[ "a" ] };
    a = StringView( a[ "b" ].mString );
    TAC_ASSERT( a.mString == "inner" );
  }

  // AddChild( key ) replaces an existing child
  {
    Json json;
    *json.AddChild( StringView( "a" ) ) = 1;
    *json.AddChild( StringView( "a" ) ) = 2;
    TAC_ASSERT( json.mObjectChildrenMap.size() == 1 );
    TAC_ASSERT( json[ "a" ].mNumber == 2 );
  }

  // FindChild
  {
    Json json;
    json[ "a" ] = true;
    const Json& constJson{ json };
    const Json* found{ constJson.FindChild( "a" ) };
    TAC_ASSERT( found && found->mBoolean );
    TAC_ASSERT( !constJson.FindChild( "b" ) );
  }

  // Numbers survive Stringify -> Parse exactly
  {
    const double numbers[]{ 0, -0.0, 1, -3, 0.1, 0.0005, 1e-7, 0.1234567890123, 3e9, 1e20, -1.5e300 };
    for( const double number : numbers )
    {
      Json json;
      json[ "n" ] = number;
      Errors errors;
      const Json parsed{ Json::Parse( json.Stringify(), errors ) };
      TAC_ASSERT( !errors );
      TAC_ASSERT( parsed.FindChild( "n" )->mNumber == number );
    }

    // Integers print without a decimal point
    Json json;
    json = 3;
    TAC_ASSERT( json.Stringify() == "3" );
  }

  // Parse errors say where they happened
  {
    Errors errors;
    const Json parsed{ Json::Parse( "{\n  \"a\": 1,\n  \"b\": tru\n}", errors ) };
    TAC_ASSERT( errors );
    TAC_ASSERT( errors.GetMessage().contains( "(line 3, column 8)" ) );
  }

  // A lone / is not a comment, and only whitespace can be between a key and its colon
  for( const char* bad : { "/ oops\n1",
                           "{ \"a\": / oops\n1 }",
                           "{ \"a\" junk : 1 }",
                           "{ \"a\" 1, \"b\": 2 }" } )
  {
    Errors errors;
    const Json parsed{ Json::Parse( bad, errors ) };
    TAC_ASSERT( errors );
  }

  // Comments, whitespace before a colon, and sloppy commas are allowed
  {
    Errors errors;
    const Json parsed{ Json::Parse( "// top\n{ \"a\" \n : // value\n [ ,1 2, ] }", errors ) };
    TAC_ASSERT( !errors );
    const Json* a{ parsed.FindChild( "a" ) };
    TAC_ASSERT( a && a->mArrayElements.size() == 2 );
    TAC_ASSERT( a->mArrayElements[ 0 ]->mNumber == 1 );
    TAC_ASSERT( a->mArrayElements[ 1 ]->mNumber == 2 );
  }

  // Parsing part of a buffer doesn't read past byteCount
  {
    Errors errors;
    const Json parsed{ Json::Parse( "12345", 2, errors ) };
    TAC_ASSERT( !errors );
    TAC_ASSERT( parsed.mNumber == 12 );
  }
}
