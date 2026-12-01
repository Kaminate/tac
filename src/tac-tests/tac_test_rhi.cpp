#include "tac_tests.h"

#include "tac-rhi/identifier/tac_id_collection.h"
#include "tac-std-lib/error/tac_assert.h"

namespace Tac
{
  static bool Contains( const IdCollection& ids, const int id )
  {
    for( const int allocated : ids )
      if( allocated == id )
        return true;
    return false;
  }
}

void Tac::IdCollectionUnitTest()
{
  // Ids are handed out in order
  {
    IdCollection ids;
    TAC_ASSERT( ids.Alloc() == 0 );
    TAC_ASSERT( ids.Alloc() == 1 );
    TAC_ASSERT( ids.Alloc() == 2 );
    TAC_ASSERT( ids.size() == 3 );
  }

  // Iteration only visits allocated ids
  {
    IdCollection ids;
    const int id0 { ids.Alloc() };
    const int id1 { ids.Alloc() };
    const int id2 { ids.Alloc() };
    ids.Free( id1 );
    TAC_ASSERT( ids.size() == 2 );
    TAC_ASSERT( Contains( ids, id0 ) );
    TAC_ASSERT( !Contains( ids, id1 ) );
    TAC_ASSERT( Contains( ids, id2 ) );

    // A freed id gets reused
    TAC_ASSERT( ids.Alloc() == id1 );
    TAC_ASSERT( ids.size() == 3 );

    ids.Free( id0 );
    ids.Free( id2 );
    ids.Free( id1 );
    TAC_ASSERT( ids.size() == 0 );
    TAC_ASSERT( ids.begin() == ids.end() );
  }

  // Growing past the initial capacity keeps ids unique
  {
    IdCollection ids;
    const int n { 100 };
    for( int i {}; i < n; ++i )
      TAC_ASSERT( ids.Alloc() == i );
    TAC_ASSERT( ids.size() == n );

    for( int i {}; i < n; i += 2 )
      ids.Free( i );
    TAC_ASSERT( ids.size() == n / 2 );
    for( int i {}; i < n; ++i )
      TAC_ASSERT( Contains( ids, i ) == ( i % 2 == 1 ) );
  }
}
