#pragma once

#include "tac-engine-core/asset/tac_asset.h"
#include "tac-std-lib/dataprocess/tac_hash.h"
#include "tac-std-lib/error/tac_error_handling.h"


namespace Tac
{
  struct AssetHash
  {
    AssetHash() = default;
    AssetHash( AssetPathStringView );

    HashValue mHashValue{};
  };

  inline bool operator == ( const AssetHash& a, const AssetHash& b ) { return a.mHashValue == b.mHashValue; }
  inline bool operator <  ( const AssetHash& a, const AssetHash& b ) { return a.mHashValue < b.mHashValue; }

  // Lets AssetHash be a key in Tac::Map and Tac::Set
  inline auto Hash( const AssetHash& h ) -> HashValue { return h.mHashValue; }

  struct AssetHashCache
  {
    static void Init( Errors& );
    static void Uninit();
    static auto GetPathFromHash( AssetHash ) -> AssetPathStringView;
  };

} // namespace Tac
