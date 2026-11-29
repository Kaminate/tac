#include "tac_string_meta.h" // self-inc
#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/dataprocess/tac_json.h"
#include "tac-std-lib/meta/tac_meta.h"
namespace Tac
{
  struct MetaString : public MetaType
  {
    auto GetName() const -> const char* override                                                            { return "String"; }
    auto GetSizeOf() const -> int override                                                          { return sizeof( String ); }
    auto ToString( const void* s ) const -> String override                                            { return AsStringRef( s ); }
    auto ToNumber( const void* s ) const -> float override                                            { return Atof( AsStringRef( s ) ); }
    void        Cast( CastParams castParams ) const override                                        { AsStringRef( castParams.mDst ) = castParams.mSrcType->ToString( castParams.mSrc ); }
    void        JsonSerialize( Json* json, const void* s ) const override                           { json->SetString( AsStringRef( s ) ); }
    void        JsonDeserialize( const Json* json ,void* s ) const override                         { AsStringRef( s ) = json->mString; }
    auto ToInt( const void* s ) const -> int                                                        { return Atoi( AsStringRef( s ) ); };
    bool        Equals( const void* a, const void* b ) const override                               { return AsStringRef( a ) == AsStringRef( b ); }
    void        Copy( CopyParams cp ) const override                                                { AsStringRef( cp.mDst ) = AsStringRef( cp.mSrc ); }

  private:
    static auto AsStringRef( const void* s ) -> const String&                                               { return *( String* )s; }
    static dynmc String& AsStringRef( dynmc void* s )                                               { return *( String* )s; }
  };

  TAC_META_IMPL_TYPE( String, MetaString );

} // namespace Tac


