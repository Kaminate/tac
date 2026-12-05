#pragma once

#include "tac-std-lib/string/tac_string_view.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h"

namespace Tac
{
  // Guaranteed to be null terminated.
  // If the string is too long, it will be truncated with "..."
  struct ShortFixedString
  {
    struct Data // For va() in tac_string_format.h
    {
      char* mBuf      {};
      int*  mSize     {};
      int   mCapacity {};
    };

    using Arg = StringView;
    static auto Concat( Arg, Arg, Arg, Arg, Arg, Arg, Arg, Arg ) -> ShortFixedString;
    static auto Concat( Arg, Arg, Arg, Arg, Arg, Arg, Arg ) -> ShortFixedString;
    static auto Concat( Arg, Arg, Arg, Arg, Arg, Arg ) -> ShortFixedString;
    static auto Concat( Arg, Arg, Arg, Arg, Arg ) -> ShortFixedString;
    static auto Concat( Arg, Arg, Arg, Arg ) -> ShortFixedString;
    static auto Concat( Arg, Arg, Arg ) -> ShortFixedString;
    static auto Concat( Arg, Arg ) -> ShortFixedString;

    ShortFixedString() = default;
    ShortFixedString( const char* );
    ShortFixedString( const char*, int );
    ShortFixedString( StringView );
    bool empty() const;
    auto size() const -> int;
    auto capacity() const -> int;
    auto data() const -> const char*;
    void assign( StringView );
    auto front() dynmc -> dynmc char&;
    auto front() const -> const char&;
    auto back() dynmc -> dynmc char&;
    auto back() const -> const char&;
    auto begin() dynmc -> dynmc char*;
    auto begin() const -> const char*;
    auto end() dynmc -> dynmc char*;
    auto end() const -> const char*;
    Data GetData();
    auto operator []( int ) dynmc -> dynmc char&;
    auto operator []( int ) const -> const char&;
    auto operator += ( char ) -> ShortFixedString&;
    auto operator += ( StringView ) -> ShortFixedString&;
    operator StringView() const;

  private:

    static const int N         { 100 };
    int              mSize     {};
    char             mBuf[ N ] { "" };
  };

  // -----------------------------------------------------------------------------------------------

  auto ToShortFixedString( int ) -> ShortFixedString;
  auto ToShortFixedString( unsigned int ) -> ShortFixedString;
  auto ToShortFixedString( unsigned long long ) -> ShortFixedString;
  auto ToShortFixedString( float ) -> ShortFixedString;
  auto ToShortFixedString( double ) -> ShortFixedString;

} // namespace Tac

