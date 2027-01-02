#include "tac_component_registry.h" // self-inc

#include "tac-std-lib/string/tac_string.h"

namespace Tac
{
  // I wonder if these can be out of sync between different builds of the exe
  // or between server/clients
  // maybe it should be sorted by entry name or something?

  static FixedVector< ComponentInfo, 20 > sComponentInfos;

  auto ComponentInfo::Iterate::begin() -> ComponentInfo* { return sComponentInfos.begin(); }
  auto ComponentInfo::Iterate::end() -> ComponentInfo*   { return sComponentInfos.end(); }

  auto ComponentInfo::GetIndex() const -> int
  {
    return ( int )( this - sComponentInfos.data() );
  }

  auto ComponentInfo::Register() -> ComponentInfo*
  {
    sComponentInfos.push_back( ComponentInfo() );
    return &sComponentInfos.back();
  }

  auto ComponentInfo::Find( const char* name ) -> ComponentInfo*
  {
    for( ComponentInfo& entry : sComponentInfos )
      if( !StrCmp( entry.mName, name ) )
        return &entry;
    return nullptr;
  }

} // namespace Tac

