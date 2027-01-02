#include "tac_string_literal.h" // self-inc

#include "tac-std-lib/string/tac_string.h" // StrLen

namespace Tac
{
  StringLiteral::StringLiteral( const char* str  ) : mStr( str ) {}
  auto StringLiteral::begin() const -> const char* { return mStr; }
  auto StringLiteral::end() const -> const char*   { return mStr + size(); }
  auto StringLiteral::size() const -> int  { return StrLen( mStr ); }
  auto StringLiteral::data() const -> const char*  { return mStr; }
  auto StringLiteral::c_str() const -> const char* { return mStr; }
} // namespace Tac

