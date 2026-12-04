#include "tac_text_parser.h" // self-inc

#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h"

#if TAC_SHOULD_IMPORT_STD()
import std;
#else
#include <charconv> // std::from_chars
#endif

namespace Tac
{

  ParseData::ParseData( StringView str ) : mStr( str ) { }

  ParseData::ParseData( const char* bytes ) : mStr ( bytes ) { }

  ParseData::ParseData( const char* bytes, int byteCount ) : mStr ( bytes, byteCount ) { }

  ParseData::ParseData( const char* begin, const char* end ) : mStr( begin, end ) { }

  auto ParseData::EatByte() -> const char*
  {
    return EatBytes( 1 );
  }

  auto ParseData::EatBytes( const int byteCount ) -> const char*
  {
    const char* bytes { PeekBytes( byteCount ) };
    mIByte += bytes ? byteCount : 0;
    return bytes;
  }

  auto ParseData::EatRestOfLine() -> StringView
  {
    const char* strBegin { GetPos() };
    do
    {
      if( PeekNewline() )
      {
        const char* strEnd { GetPos() };
        EatNewLine();
        // The \r\n will be eaten but not returned
        return { strBegin, strEnd };
      }
    } while( EatByte() );

    // Have reached EOF
    return { strBegin, GetPos() };
  }

  bool ParseData::EatNewLine()
  {
    const int iByte { mIByte };
    mIByte += PeekNewline();
    return iByte != mIByte;
  }

  bool ParseData::EatWhitespace()
  {
    const int result { PeekWhitespace() };
    mIByte += result;
    return result > 0;
  }

  // Parses directly as T (rather than double then cast) so floats round once, correctly
  template< typename T >
  static auto EatNumber( ParseData* parseData ) -> Optional< T >
  {
    parseData->EatWhitespace();
    const char* begin { parseData->GetPos() };
    const char* end   { begin + parseData->GetRemainingByteCount() };

    T t {};
    const auto [ ptr, ec ] { std::from_chars( begin, end, t ) };
    if( ec != std::errc{} )
      return {}; // not a number, or out of range

    parseData->EatBytes( ( int )( ptr - begin ) );
    return t;
  }

  auto ParseData::EatFloat() -> Optional< float >   { return EatNumber< float >( this ); }
  auto ParseData::EatDouble() -> Optional< double > { return EatNumber< double >( this ); }
  auto ParseData::EatInt() -> Optional< int >       { return EatNumber< int >( this ); }

  auto ParseData::EatWord() -> StringView
  {
    EatWhitespace();
    const char* stringBegin { GetPos() };
    while( !PeekWhitespace() && EatByte() ) {}
    return { stringBegin, GetPos() };
  }

  bool ParseData::EatUntilCharIsNext( const char c )
  {
    while( const char* next{ PeekByte() } )
    {
      if( *next == c )
        return true;
      EatByte();
    }
    return false;
  }

  bool ParseData::EatUntilCharIsPrev( const char c )
  {
    while( GetRemainingByteCount() )
    {
      const char* eaten { EatByte() };
      if( !eaten )
        return false;

      if( *eaten == c )
        return true;
    }
    return false;
  }

  bool ParseData::EatStringExpected( const StringView str )
  {
    const int iByte { mIByte };
    mIByte += PeekStringExpected( str ) ? str.size() : 0;
    return iByte != mIByte;
  }

  auto ParseData::PeekByte()  const -> const char*
  {
    return PeekBytes( 1 );
  }

  auto ParseData::PeekBytes( const int byteCount ) const -> const char*
  {
    return ( byteCount <= GetRemainingByteCount() ) ? GetPos() : nullptr;
  }

  auto ParseData::PeekNewline() const -> int
  {
    if( PeekStringExpected( "\r\n" ) )
      return 2;
    if( PeekStringExpected( "\n" ) )
      return 1;
    return 0;
  }

  char ParseData::PeekByteUnchecked() const
  {
    return mStr[ mIByte ];
  }

  // returns the number of bytes between the current position and the next non-whitespace character
  //
  // this return value is useful to skip over whitespace
  auto ParseData::PeekWhitespace() const -> int
  {
    const char* pos { GetPos() };
    const int   remainingCharCount { GetRemainingByteCount() };
    for( int i{}; i < remainingCharCount; ++i )
    {
      const char c { pos[ i ] };
      if( !IsSpace( c ) )
        return i;
    }
    return remainingCharCount;
  }

  bool ParseData::PeekStringExpected( const StringView expected ) const
  {
    const char* actual { PeekBytes( expected.size() ) };
    const bool result { actual && StringView( actual, expected.size() ) == expected };
    return result;
  }

  auto ParseData::GetPos() const -> const char*
  {
    return mStr.data() + mIByte;

  }

  auto ParseData::GetPosLineNumber() const -> int
  {
    int line{ 1 };
    for( int i{}; i < mIByte; ++i )
      line += mStr.data()[ i ] == '\n';
    return line;
  }

  auto ParseData::GetPosColumnNumber() const -> int
  {
    int column{ 1 };
    for( int i{ mIByte }; i > 0 && mStr.data()[ i - 1 ] != '\n'; --i )
      ++column;
    return column;
  }

  auto ParseData::GetRemainingByteCount() const -> int { return mStr.size() - mIByte; }

  ParseData::operator bool() const
  {
    return GetRemainingByteCount() > 0;
  }
} // namespace Tac
