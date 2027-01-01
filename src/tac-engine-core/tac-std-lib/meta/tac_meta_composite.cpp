#include "tac_meta_composite.h" // self-inc

#include "tac-std-lib/algorithm/tac_algorithm.h"
#include "tac-std-lib/dataprocess/tac_json.h"
#include "tac-std-lib/meta/tac_meta.h"
#include "tac-std-lib/dataprocess/tac_log.h"

namespace Tac
{
  // Unknown fields are usually left over from a renamed or deleted member
  static void WarnUnknownFields( const MetaCompositeType* metaType,
                                 const Json* json,
                                 const MetaCompositeType::JsonOptions& options )
  {
    for( const auto& [ key, _ ] : json->mObjectChildrenMap )
      if( !metaType->FindMember( key ) && !Contains( options.mSkip, StringView( key ) ) )
        LogApi::LogMessagePrintLine( String() + metaType->GetName() + ": unknown field \"" + key + "\"",
                                     LogApi::kWarning );
  }

  void MetaCompositeType::SetName( const char* name )    { mName = name; }
  void MetaCompositeType::SetSize( int size )            { mSize = size; }
  void MetaCompositeType::AddMetaMember( MetaMember m )  { mMetaVars.push_back( m ); }
  auto MetaCompositeType::GetName() const -> const char* { return mName; }
  auto MetaCompositeType::GetSizeOf() const -> int       { return mSize; }

  auto MetaCompositeType::ToString( const void* ) const -> String
  {
    TAC_ASSERT_INVALID_CODE_PATH;
    return {};
  }

  auto MetaCompositeType::ToNumber( const void* ) const -> float
  {
    TAC_ASSERT_INVALID_CODE_PATH;
    return {};
  }

  void MetaCompositeType::Cast( const CastParams castParams ) const
  {
    if( castParams.mSrcType == this )
    {
      const CopyParams copyParams
      {
        .mDst { castParams.mDst },
        .mSrc { castParams.mSrc },
      };
      Copy( copyParams );
      return;
    }
    
    TAC_ASSERT_INVALID_CODE_PATH;
  }

  auto MetaCompositeType::GetMember( int i ) const -> const MetaMember& { return mMetaVars[ i ]; }

  auto MetaCompositeType::GetMemberCount() const -> int { return mMetaVars.size(); }

  auto MetaCompositeType::FindMember( const StringView name ) const -> const MetaMember*
  {
    for( const MetaMember& member : mMetaVars )
      if( member.mName == name )
        return &member;
    return nullptr;
  }

  void MetaCompositeType::JsonSerialize( Json* json, const void* v ) const { JsonSerialize( json, v, JsonOptions{} ); }

  void MetaCompositeType::JsonSerialize( Json* json, const void* v, const JsonOptions& options ) const
  {
    const int n{ GetMemberCount() };
    for( int i {}; i < n; ++i )
    {
      const MetaMember& member { GetMember( i ) };
      if( Contains( options.mSkip, member.mName ) )
        continue;

      const void* settingBytes { member.Get( v ) };
      Json& child { json->GetChild( member.mName ) };
      member.mMetaType->JsonSerialize( &child, settingBytes );
    }
  }

  void MetaCompositeType::JsonDeserialize( const Json* json, void* v ) const { JsonDeserialize( json, v, JsonOptions{} ); }

  void MetaCompositeType::JsonDeserialize( const Json* json, void* v, const JsonOptions& options ) const
  {
    WarnUnknownFields( this, json, options );

    const int n{ GetMemberCount() };
    for( int i {}; i < n; ++i )
    {
      const MetaMember& member { GetMember( i ) };
      if( Contains( options.mSkip, member.mName ) )
        continue;

      if( const Json* child{ json->FindChild( member.mName ) } )
      {
        member.mMetaType->JsonDeserialize( child, member.Get( v ) );
      }
    }
  }

  bool MetaCompositeType::Equals( const void* a, const void* b ) const
  {
    for( const MetaMember& metaMember : mMetaVars )
    {
      const void* aMember{ metaMember.Get( a ) };
      const void* bMember{ metaMember.Get( b ) };
      if( !metaMember.mMetaType->Equals( aMember, bMember ) )
        return false;
    }

    return true;
  }

  void MetaCompositeType::Copy( CopyParams copyParams ) const
  {
    for( const MetaMember& metaMember : mMetaVars )
    {
      const CopyParams memberCopyParams
      {
        .mDst { metaMember.Get( copyParams.mDst ) },
        .mSrc { metaMember.Get( copyParams.mSrc ) },
      };
      metaMember.mMetaType->Copy( memberCopyParams );
    }
  }

} // namespace Tac

