#pragma once

#include "tac-std-lib/tac_ints.h"
#include "tac-std-lib/containers/tac_vector.h"

namespace Tac
{
  using Codepoint = u32; // Unicode codepoint

  using CodepointString = Vector< Codepoint >;

  struct CodepointView
  {
    CodepointView() = default;
    CodepointView( const Codepoint*, int );
    CodepointView( const CodepointString& );
    auto operator[]( int ) const -> Codepoint;
    auto data() const -> const Codepoint*;
    auto begin() const -> const Codepoint*;
    auto end() const -> const Codepoint*;
    auto size() const -> int;
    auto empty() const -> bool;
    const Codepoint* mCodepoints     {};
    int              mCodepointCount {};
  };

  bool operator == ( CodepointView, CodepointView );
  bool operator != ( CodepointView, CodepointView );

  auto IsAsciiCharacter( Codepoint ) -> bool;
  auto EncodeUTF8( Codepoint, char out[ 4 ] ) -> int;
} // namespace Tac
