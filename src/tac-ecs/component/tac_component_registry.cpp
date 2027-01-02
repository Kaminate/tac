#include "tac_component_registry.h" // self-inc

#include "tac-std-lib/string/tac_string.h"

namespace Tac
{
  // I wonder if these can be out of sync between different builds of the exe
  // or between server/clients
  // maybe it should be sorted by entry name or something?

  static FixedVector< ComponentInfo, 10 > sSystemInfos;

  auto ComponentInfo::Iterate::begin() -> ComponentInfo* { return sSystemInfos.begin(); }
  auto ComponentInfo::Iterate::end() -> ComponentInfo*   { return sSystemInfos.end(); }

  auto ComponentInfo::GetIndex() const -> int
  {
    return ( int )( this - sSystemInfos.data() );
  }

  auto ComponentInfo::Register() -> ComponentInfo*
  {
    sSystemInfos.push_back( ComponentInfo() );
    return &sSystemInfos.back();
  }

  auto ComponentInfo::Find( const char* name ) -> ComponentInfo*
  {
    for( ComponentInfo& entry : sSystemInfos )
      if( !StrCmp( entry.mName, name ) )
        return &entry;
    return nullptr;
  }

} // namespace Tac

