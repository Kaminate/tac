#include "tac_string.h" // self-inc

#include "tac-std-lib/math/tac_math.h"
#include "tac-std-lib/algorithm/tac_algorithm.h"
#include "tac-std-lib/tac_ints.h"
#include "tac-std-lib/memory/tac_memory.h"
#include "tac-std-lib/string/tac_string_view.h"
#include "tac-std-lib/dataprocess/tac_text_parser.h"


// -------------------------------------------------------------------------------------------------

namespace Tac
{

  static auto ItoaU64( u64 val, int base = 10 ) -> String
  {
    if( !val )
      return "0";

    TAC_ASSERT( base >= 2 && base <= 16);

    String s;
    while( val )
    {
      const int i{ ( int )( val % base ) };
      const char c{ "0123456789abcdef"[ i ] };
      val /= base;
      s.push_back(c);
    }

    Reverse( s.begin(), s.end() );
    return s;
  }
  static auto ItoaI64( i64 val, int base = 10 ) -> String
  {
    const String s{ ItoaU64( ( u64 )( val > 0 ? val : -val ), base ) };
    return val < 0 ? '-' + s : s;
  }

  String::String( StringView rhs ) { append( rhs.mStr, rhs.mLen ); }
  String::String( const String& rhs )
  {
    assign( rhs );
  }
  String::String( String&& rhs ) noexcept
  {
    *this = ( String&& )rhs;
  }
  String::String( int len, char c )
  {
    reserve( len );
    for( int i {}; i < len; ++i )
      mStr[ i ] = c;
    mStr[ mLen = len ] = '\0';
    //mLen = len;
  }
  String::String( const char* begin, const char* end ) { append( begin, ( int )( end - begin ) ); }
  String::String( const char* str, int len )           { append( str, len ); }
  String::String( const char* str )                    { assign( str ); }
  String::~String()
  {
    if( mStr != mSSOBuffer )
      TAC_DELETE[] mStr;
    mStr = mSSOBuffer;
    mLen = 0;
  }

  void String::clear()                   { assign( "" ); }
  bool String::empty() const             { return !mLen; }
  auto String::c_str() const             -> const char*  { return mStr; }
  auto String::size() const              -> int          { return mLen; }
  auto String::data() const              -> const char*  { return mStr; }
  auto String::operator[]( int i ) const -> char         { return mStr[ i ]; }
  auto String::operator[]( int i )       -> char&        { return mStr[ i ]; }
  void String::reserve( int newLen )
  {
    const int newCapacity{ newLen + 1 };
    if( newCapacity <= mCapacity )
      return;
    auto* newStr{ TAC_NEW char[ newCapacity ] };
    MemCpy( newStr, mStr, mLen );
    newStr[ mLen ] = '\0';
    if( mStr != mSSOBuffer )
      TAC_DELETE[] mStr;
    mStr = newStr;
    mCapacity = newCapacity;
  }
  void String::resize( int lenNotIncNull )
  {
    reserve( lenNotIncNull );
    mStr[ mLen = lenNotIncNull ] = '\0';
  }

  void String::replace( StringView a, StringView b )
  {
    String result;
    StringView remainder { *this };
    for( ;; )
    {
      const int i { remainder.find( a ) };
      if( i == npos )
        break;

      result += remainder.substr( 0, i );
      result += b;

      remainder.remove_prefix( i + a.size() );
    }

    result += remainder;
    *this = result;
  }

  void String::pop_back()
  {
    TAC_ASSERT( mLen );
    mStr[ --mLen ] = '\0';
  }

  auto String::find_last_of( const char* c ) const -> int
  {
    int cLen{ StrLen( c ) };
    int iFound{ npos };
    for( int i{}; i < mLen; ++i )
    {
      char myStrChar{ mStr[ i ] };
      for( int j{}; j < cLen; ++j )
      {
        char queryChar{ c[ j ] };
        if( myStrChar == queryChar )
        {
          iFound = i;
        }
      }
    }
    return iFound;
  }
  auto String::find( const String& substr ) const -> int
  {
    if( substr.mLen > mLen )
      return npos;
    for( int i{}; i <= mLen - substr.mLen; ++i )
      if( MemCmp( mStr + i, substr.mStr, substr.mLen ) == 0 )
        return i;
    return npos;
  }
  auto String::find( char c ) const -> int                    { return StringView( this->data(), this->size() ).find_first_of( c ); }
  bool String::contains( const StringView s ) const           { return npos != find( s ); }
  bool String::contains( char c ) const                       { return npos != find( c ); }
  auto String::substr( int pos, int len ) const -> String
  {
    const int remainingLen{ mLen - pos };
    const int resultLen{ len == npos ? remainingLen : Min( remainingLen, len ) };
    return { mStr + pos, resultLen };
  }
  void String::operator = ( const char* str )                 { assign( StringView( str ) ); }
  void String::operator = ( const String& str )               { assign( str.c_str(), str.size() ); }
  void String::operator = ( String&& str ) noexcept
  {
    if( this == &str )
      return;

    // A small string lives inside str.mSSOBuffer, so it can't be stolen. Copying it is cheap.
    if( str.mStr == str.mSSOBuffer )
    {
      assign( str.mStr, str.mLen );
    }
    else
    {
      if( mStr != mSSOBuffer )
        TAC_DELETE[] mStr;

      mStr = str.mStr;
      mLen = str.mLen;
      mCapacity = str.mCapacity;
      str.mStr = str.mSSOBuffer;
      str.mCapacity = ssocapacity;
    }

    str.mLen = 0;
    str.mStr[ 0 ] = '\0';
  }
  void String::operator = ( const StringView str )            { assign( str.data(), str.size() ); }
  auto String::operator += ( char c ) -> String&              { append( &c, 1 ); return *this; }
  auto String::operator += ( const StringView sv ) -> String& { append( sv.data(), sv.size() ); return *this; }

  void String::erase( int pos, int len )
  {
    const int end_pos { len == npos ? mLen : pos + len };
    String copy;
    for( int i {}; i < mLen; ++i )
      if( i < pos || i >= end_pos )
        copy.push_back( mStr[ i ] );
    *this = copy;
  }

  void String::push_back( char c )               { append( &c, 1 ); }
  bool String::starts_with( StringView s ) const { return mLen >= s.mLen && MemCmp( mStr, s.mStr, s.mLen ) == 0; }
  bool String::starts_with( char c ) const       { return mLen && mStr[ 0 ] == c; }
  bool String::ends_with( StringView s ) const
  {
    return mLen >= s.mLen && MemCmp( mStr + mLen - s.mLen, s.mStr, s.mLen ) == 0;
  }
  bool String::ends_with( char c ) const         { return mLen && back() == c; }

  void String::assign( const StringView s )
  {
    assign( s.data(), s.size() );
  }

  void String::assign( const char* str, int len )
  {
    reserve( len );
    MemMove( mStr, str, len );
    mStr[ mLen = len ] = '\0';
  }

  void String::append( const char* str, int len )
  {
    const int newLen { mLen + len };
    if( newLen + 1 > mCapacity )
    {
      const UPtr offset { ( UPtr )str - ( UPtr )mStr };
      const bool aliased { offset < ( UPtr )mLen };
      reserve( Max( newLen, mCapacity * 2 - 1 ) );
      str = aliased ? mStr + offset : str;
    }

    MemCpy( mStr + mLen, str, len );
    mStr[ mLen = newLen ] = '\0';
  }
  void String::append( const char* str )
  {
    append( str, StrLen( str ) );
  }
  void String::append( const String& s )              { *this += s;               }
  void String::prepend( const String& s )             { *this = s + *this;        }
  auto String::begin() dynmc -> dynmc char*           { return mStr;              }
  auto String::begin() const -> const char*           { return mStr;              }
  auto String::end() dynmc -> dynmc char*             { return mStr + mLen;       }
  auto String::end() const -> const char*             { return mStr + mLen;       }
  auto String::back() -> char&                        { return mStr[ mLen - 1 ];  }
  char String::back() const                           { return mStr[ mLen - 1 ];  }
  auto String::front() -> char&                       { return *mStr;             }
  char String::front() const                          { return *mStr;             }
  auto String::compare( const char* s ) const  -> int { return StrCmp( mStr, s ); }

  // This constexpr implicit conversion function, which calls constexpr StringView(),
  // allows for String() == StringView()
  //constexpr String::operator StringView() const noexcept { return StringView( mStr, mLen ); }

} // namespace Tac


bool Tac::IsSpace( const char c )
{
  return StringView( " \t\n\v\f\r" ).find_first_of( c ) != StringView::npos;
}

bool Tac::IsDigit( const char c )
{
  return c >= '0' && c <= '9';
}

bool Tac::IsAlpha( const char c )
{
  return
    ( c >= 'A' && c <= 'Z' ) ||
    ( c >= 'a' && c <= 'z' );
}

auto Tac::Itoa( int val, int base ) -> Tac::String
{
  return ItoaI64( ( i64 )val, base );
}

auto Tac::Atof( const StringView s ) -> float
{
  ParseData data( s );
  data.EatWhitespace();
  data.EatStringExpected( "+" );
  return data.EatFloat().GetValueOr( 0 );
}

auto Tac::Atoi( const StringView s ) -> int
{
  ParseData data( s );
  data.EatWhitespace();
  data.EatStringExpected( "+" );
  return data.EatInt().GetValueOr( 0 );
}

auto Tac::ToString( unsigned int val ) -> Tac::String       { return ItoaU64( ( u64 )val ); }
auto Tac::ToString( unsigned long long val ) -> Tac::String { return ItoaU64( ( u64 )val ); }
auto Tac::ToString( int val ) -> Tac::String                { return Itoa( val ); }
auto Tac::ToString( char c ) -> Tac::String                 { return { 1, c }; }
auto Tac::ToString( const void* val ) -> Tac::String        { return "0x" + ItoaU64( ( u64 )val, 16 ); }
auto Tac::ToString( const double val ) -> Tac::String
{
  const bool isNegative{ val < 0 };
  const double absVal{ Abs( val ) };
  //const double epsilon{ 0.0001 };
  const double fractionalVal{ absVal - ( u64 )absVal };
  const int places{ 1000 };

  String result;
  result += isNegative ? "-" : "";
  result += ItoaU64( ( u64 )absVal );

  String fractionalStr{ ItoaU64( ( u64 )( fractionalVal * places ) ) };
  while( fractionalStr.size() < 3 )
    fractionalStr.prepend( "0" );
  while( fractionalStr.ends_with( '0' ) )
    fractionalStr.pop_back();

  if( !fractionalStr.empty() )
  {
    result += ".";
    result += fractionalStr;
  }

  return result;
}

auto Tac::ToString( float val ) -> Tac::String
{
  return ToString( ( double )val );
}

bool Tac::operator == ( const StringView a, const StringView b )
{
  return a.size() == b.size() && !MemCmp( a.data(), b.data(), a.size() );
}

//bool          Tac::operator == ( const StringView a, const String& b ) { return a == b; }
//bool          Tac::operator == ( const String& a, const StringView b ) { return ( StringView )a == b; }
//bool          Tac::operator == ( const String& a, const char* b )       { return ( StringView )a == StringView( b ); }
//bool          Tac::operator == ( const StringView a, const char* b )   { return a == StringView( b ); }
//bool          Tac::operator == ( const char* a, const StringView b )   { return StringView( a ) == b; }
auto Tac::operator + ( char c, const String& s ) -> String
{
  String result;
  result += c;
  result += s;
  return result;
}
auto Tac::operator + ( const String& s, char c ) -> String
{
  String result { s };
  result += c;
  return result;
}
auto Tac::operator + ( const String& s, const char* c ) -> String
{
  String result { s };
  result += c;
  return result;
}
auto Tac::operator + ( const String& lhs, const String& rhs ) -> String
{
  String result;
  result += lhs;
  result += rhs;
  return result;
}
auto Tac::operator + ( const String& lhs, const StringView rhs ) -> String
{
  String result{ lhs };
  result += rhs;
  return result;
}
auto Tac::operator + ( StringView a, const char* b ) -> String   { return String( a ) + String( b ); }
auto Tac::operator + ( StringView a, const String& b ) -> String { return String( a ) + b; }
auto Tac::operator + ( const char* a, const String& b ) -> String{ return String( a ) + b; }
auto Tac::operator + ( const char* a, StringView b ) -> String   { return String( a ) + String( b ); }
bool Tac::operator == ( const String& a, const String& b )
{
  return a.mLen == b.mLen && 0 == StrCmp( a.mStr, b.mStr );
}
bool Tac::operator != ( const String& a, const String& b ) { return !( a == b ); }
bool Tac::operator < ( const String& a, const String& b )  { return StrCmp( a.c_str(), b.c_str() ) < 0; }
bool Tac::operator > ( const String& a, const String& b )  { return StrCmp( a.c_str(), b.c_str() ) > 0; }




