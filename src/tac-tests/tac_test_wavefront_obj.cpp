#include "tac_tests.h"

#include "tac-engine-core/assetmanagers/obj/tac_model_asset_loader_obj.h"
#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/string/tac_string_view.h"

namespace Tac
{
  static auto LoadObj( const StringView text ) -> WavefrontObj
  {
    return WavefrontObj::Load( text.data(), text.size() );
  }

  static bool HasPositions( const WavefrontObj::Face& face, const int a, const int b, const int c )
  {
    return face.mVertexes[ 0 ].miPosition == a
      && face.mVertexes[ 1 ].miPosition == b
      && face.mVertexes[ 2 ].miPosition == c;
  }
}

void Tac::WavefrontObjUnitTest()
{
  // Triangle
  {
    const WavefrontObj obj{ LoadObj( "v 0 0 0\nv 1 0 0\nv 1 1 0\nf 1 2 3\n" ) };
    TAC_ASSERT( obj.mPositions.size() == 3 );
    TAC_ASSERT( obj.mFaces.size() == 1 );
    TAC_ASSERT( HasPositions( obj.mFaces[ 0 ], 0, 1, 2 ) );
  }

  // Quad, with texcoords and normals, and windows line endings
  {
    const WavefrontObj obj{ LoadObj( "f 1/5/9 2/6/10 3/7/11 4/8/12\r\n" ) };
    TAC_ASSERT( obj.mFaces.size() == 2 );
    TAC_ASSERT( HasPositions( obj.mFaces[ 0 ], 0, 1, 2 ) );
    TAC_ASSERT( HasPositions( obj.mFaces[ 1 ], 0, 2, 3 ) );
    for( const WavefrontObj::Face& face : obj.mFaces )
      for( const WavefrontObj::Vertex& vertex : face.mVertexes )
      {
        TAC_ASSERT( vertex.miTexCoord == vertex.miPosition + 4 );
        TAC_ASSERT( vertex.miNormal == vertex.miPosition + 8 );
      }
  }

  // Pentagon, followed by a triangle
  {
    const WavefrontObj obj{ LoadObj( "f 1 2 3 4 5\nf 6 7 8" ) };
    TAC_ASSERT( obj.mFaces.size() == 4 );
    TAC_ASSERT( HasPositions( obj.mFaces[ 0 ], 0, 1, 2 ) );
    TAC_ASSERT( HasPositions( obj.mFaces[ 1 ], 0, 2, 3 ) );
    TAC_ASSERT( HasPositions( obj.mFaces[ 2 ], 0, 3, 4 ) );
    TAC_ASSERT( HasPositions( obj.mFaces[ 3 ], 5, 6, 7 ) );
  }
}
