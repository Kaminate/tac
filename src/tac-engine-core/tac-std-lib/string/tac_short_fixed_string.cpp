#include "tac_short_fixed_string.h" // self-inc

#include "tac-std-lib/string/tac_string_view.h"
#include "tac-std-lib/error/tac_assert.h"

#include <charconv> // std::to_chars

namespace Tac
{
  template< typename T >
  static auto NumberToShortFixedString( const T val ) -> ShortFixedString
  {
    ShortFixedString result;
    const ShortFixedString::Data data{ result.GetData() };
    char* const end{ data.mBuf + data.mCapacity - 1 }; // leave room for the null terminator
    const auto [ ptr, ec ]{ std::to_chars( data.mBuf, end, val ) };
    TAC_ASSERT( ec == std::errc{} ); // The longest number is ~24 chars
    *ptr = '\0';
    *data.mSize = ( int )( ptr - data.mBuf );
    return result;
  }

  // -----------------------------------------------------------------------------------------------

  static void FixedStringAppend( const ShortFixedString::Data& data, const StringView sv )
  {
    const int oldSize { *data.mSize };
    const int maxSize { data.mCapacity - 1 };
    dynmc int n{ sv.size() };
    if( oldSize + n > maxSize )
      n = maxSize - oldSize;

    const char* src { sv.data() };
    MemCpy( data.mBuf + oldSize, src, n );
    const StringView dots{ "..." };
    if( n != sv.size() )
      MemCpy( data.mBuf + maxSize - dots.size(), dots.data(), dots.size() );

    const int newSize{ *data.mSize + n };
    *data.mSize = newSize;
    data.mBuf[ newSize ] = '\0';
  }

  static void FixedStringAssign( const ShortFixedString::Data& data, const StringView sv )
  {
    *data.mSize = 0;
    FixedStringAppend( data, sv );
  }

  ShortFixedString::ShortFixedString( const char* s )                       { assign( s ); }
  ShortFixedString::ShortFixedString( const char* s, int n )                { assign( StringView( s, n ) ); }
  ShortFixedString::ShortFixedString( StringView sv )                       { assign( sv ); }
  bool ShortFixedString::empty() const                                      { return !mSize; }
  auto ShortFixedString::size() const -> int                                { return mSize; }
  auto ShortFixedString::capacity() const -> int                            { return N; }
  auto ShortFixedString::data() const -> const char*                        { return mBuf; }
  void ShortFixedString::assign( const StringView sv )                      { FixedStringAssign( GetData(), sv ); }
  auto ShortFixedString::front() dynmc -> dynmc char&                       { return mBuf[ 0 ]; }
  auto ShortFixedString::front() const -> const char&                       { return mBuf[ 0 ]; }
  auto ShortFixedString::back() dynmc -> dynmc char&                        { return mBuf[ mSize - 1 ]; }
  auto ShortFixedString::back() const -> const char&                        { return mBuf[ mSize - 1 ]; }
  auto ShortFixedString::begin() dynmc -> dynmc char*                       { return mBuf; }
  auto ShortFixedString::begin() const -> const char*                       { return mBuf; }
  auto ShortFixedString::end()  dynmc -> dynmc char*                        { return mBuf + mSize;}
  auto ShortFixedString::end() const -> const char*                         { return mBuf + mSize;}
  auto ShortFixedString::GetData() -> Data                                  { return Data { .mBuf{ mBuf }, .mSize{ &mSize }, .mCapacity { N }, }; }
  auto ShortFixedString::operator []( int i ) dynmc -> dynmc char&          { return mBuf[ i ]; }
  auto ShortFixedString::operator []( int i ) const -> const char&          { return mBuf[ i ]; }
  auto ShortFixedString::operator += ( char c ) -> ShortFixedString&        { FixedStringAppend( GetData(), StringView( &c, 1 ) ); return *this; }
  auto ShortFixedString::operator += ( StringView sv ) -> ShortFixedString& { FixedStringAppend( GetData(), sv ); return *this; }
  ShortFixedString::operator StringView() const                             { return { mBuf, mSize }; }

  // -----------------------------------------------------------------------------------------------

  auto ToShortFixedString( const int v ) -> ShortFixedString                { return NumberToShortFixedString( v ); }
  auto ToShortFixedString( const unsigned int v ) -> ShortFixedString       { return NumberToShortFixedString( v ); }
  auto ToShortFixedString( const unsigned long long v ) -> ShortFixedString { return NumberToShortFixedString( v ); }
  auto ToShortFixedString( const float v ) -> ShortFixedString              { return NumberToShortFixedString( v ); }
  auto ToShortFixedString( const double v ) -> ShortFixedString             { return NumberToShortFixedString( v ); }

} // namespace Tac



