#pragma once

namespace Tac
{

  // -----------------------------------------------------------------------------------------------
  
  // String literals can be copied by value
  // mStr pointing to a c string literal using the honor system
  //
  // I like the idea of a StringLiteral class, the idea being that you KNOW that you can store
  // just a pointer and it's lifetime is forever.
  // However, the variable that we eventually store that StringLiteral into can probably also be
  // used to store strings loaded from disk. Therefore the StringLiteral turns into a String at
  // the end of the day so it might as well have been a StringView.
  struct StringLiteral
  {
    StringLiteral( const char* str = "" );
    auto size() const -> int;
    auto begin() const -> const char*;
    auto end() const -> const char*;
    auto data() const -> const char*;
    auto c_str() const -> const char*;
  private:
    const char* mStr;
  };


} // namespace Tac

