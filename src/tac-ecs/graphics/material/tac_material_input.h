#pragma once

#include "tac-std-lib/tac_ints.h"
#include "tac-std-lib/dataprocess/tac_json.h"
#include "tac-std-lib/string/tac_string_view.h"

namespace Tac
{
  // The MaterialInput describes ... $$$ todo comment
  struct MaterialInput
  {
    using UnderlyingType = u32;

    // $$$ instead of creating a custom constant buffer type, just fucking make a uberbuffer
    enum class Type : UnderlyingType
    {
      kUnknown      = 0,
      kWorldMatrix  = 1 << 0,
      kVertexBuffer = 1 << 1,
      kInputLayout  = 1 << 2,
    };

    static constexpr Type kFirstType { Type::kWorldMatrix };
    static constexpr Type kLastType  { Type::kInputLayout };

    struct TypeIterator
    {
      auto begin() const -> TypeIterator;
      auto end() const -> TypeIterator;
      Type         operator *() const;
      void         operator ++();
      bool         operator == ( const TypeIterator& ) const = default;
      Type         mType;
    };


    static auto Type_to_String( Type ) -> StringView;
    static Type          String_to_Type( StringView );

    static auto JsonLoad( const Json* ) -> MaterialInput;
    static Json          JsonSave( const MaterialInput& );

    void Set( Type );
    void Set( Type, bool );
    void Clear( Type );
    void Clear();
    bool IsSet( Type ) const;

  private:

    Type mBitfield{};
  };

} // namespace Tac

