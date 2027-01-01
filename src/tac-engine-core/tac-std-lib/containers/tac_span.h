#pragma once

namespace Tac
{
  // Span is basically a StringView for an Array/Vector/etc.
  // Span should be used to pass data to functions, but not to store the data.
  template< typename T >
  struct Span
  {
    Span( T* ts, int tCount )                  : mTs{ ts },     mTCount{ tCount } {}
    template< int N >
    Span( T ( &ts )[ N ] )                     : mTs{ ts },     mTCount{ N } {}
    Span( T* tBegin, T* tEnd )                 : mTs{ tBegin }, mTCount{ int( tEnd - tBegin ) } {}
    Span( T& t )                               : mTs{ &t },     mTCount{ 1 } {}
    Span() = default;
    Span( T&& t ) = delete;
    auto size() const -> int                   { return mTCount; }
    bool empty() const                         { return !mTCount; }
    auto operator[]( int i ) -> T&             { return mTs[ i ]; }
    auto operator[]( int i ) const -> const T& { return mTs[ i ]; }
    auto data() const -> const T*              { return mTs; }
    auto data() -> T*                          { return mTs; }
    auto begin() -> T*                         { return mTs; }
    auto begin() const -> const T*             { return mTs; }
    auto end() -> T*                           { return mTs + mTCount; }
    auto end() const -> const T*               { return mTs + mTCount; }
  private:
    T*  mTs     {};
    int mTCount {};
  };

} // namespace Tac
