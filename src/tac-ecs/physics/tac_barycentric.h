#pragma once

#include "tac-std-lib/math/tac_vector3.h"
#include "tac-std-lib/containers/tac_optional.h"

namespace Tac
{

  struct BarycentricTriInput
  {
    v3 mP;
    v3 mTri0;
    v3 mTri1;
    v3 mTri2;
  };

  struct BarycentricTriOutput
  {
    float mBary0;
    float mBary1;
    float mBary2;
  };

  auto BarycentricTriangle( BarycentricTriInput ) -> Optional< BarycentricTriOutput >;

  // ----------------------------------------------------------------------------------------------

  struct BarycentricTetInput
  {
    v3 mP;
    v3 mTet0;
    v3 mTet1;
    v3 mTet2;
    v3 mTet3;
  };

  struct BarycentricTetOutput
  {
    float mBary0;
    float mBary1;
    float mBary2;
    float mBary3;
  };

  auto BarycentricTetrahedron( BarycentricTetInput ) -> Optional< BarycentricTetOutput >;

} // namespace Tac

