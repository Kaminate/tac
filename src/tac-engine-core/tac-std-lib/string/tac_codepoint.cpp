#include "tac_codepoint.h" // self-inc

namespace Tac
{
  CodepointView::CodepointView( const Codepoint* codepoints, int codepointCount )
  {
    mCodepoints = codepoints;
    mCodepointCount = codepointCount;
  }

  CodepointView::CodepointView( const CodepointString& codepointString )
  {
    mCodepoints = codepointString.data();
    mCodepointCount = codepointString.size();
  }

  auto CodepointView::data() const -> const Codepoint*       { return mCodepoints; }
  auto CodepointView::begin() const -> const Codepoint*      { return mCodepoints; }
  auto CodepointView::end() const -> const Codepoint*        { return mCodepoints + mCodepointCount; }
  auto CodepointView::size() const -> int                    { return mCodepointCount; }
  bool CodepointView::empty() const                          { return mCodepointCount == 0; }
  auto CodepointView::operator[]( int i ) const -> Codepoint { return mCodepoints[ i ]; }
} // namespace Tac

bool Tac::operator != ( CodepointView a, CodepointView b )
{
  return !( a == b );
}

bool Tac::operator == ( CodepointView a, CodepointView b )
{
  if( a.size() != b.size() )
    return false;
  for( int i{}; i < a.size(); ++i )
    if( a[ i ] != b[ i ] )
      return false;
  return true;
}

bool Tac::IsAsciiCharacter( Codepoint codepoint ) { return codepoint < ( Codepoint )128; }

auto Tac::EncodeUTF8( const Codepoint codepoint, char out[ 4 ] ) -> int
{
  if( codepoint < 0x80 )
  {
    out[ 0 ] = ( char )codepoint;
    return 1;
  }

  if( codepoint < 0x800 )
  {
    out[ 0 ] = ( char )( 0xc0 | ( codepoint >> 6 ) );
    out[ 1 ] = ( char )( 0x80 | ( codepoint & 0x3f ) );
    return 2;
  }

  if( codepoint < 0x10000 )
  {
    out[ 0 ] = ( char )( 0xe0 | ( codepoint >> 12 ) );
    out[ 1 ] = ( char )( 0x80 | ( ( codepoint >> 6 ) & 0x3f ) );
    out[ 2 ] = ( char )( 0x80 | ( codepoint & 0x3f ) );
    return 3;
  }

  out[ 0 ] = ( char )( 0xf0 | ( ( codepoint >> 18 ) & 0x07 ) );
  out[ 1 ] = ( char )( 0x80 | ( ( codepoint >> 12 ) & 0x3f ) );
  out[ 2 ] = ( char )( 0x80 | ( ( codepoint >> 6 ) & 0x3f ) );
  out[ 3 ] = ( char )( 0x80 | ( codepoint & 0x3f ) );
  return 4;
}
