#include "tac_tests.h"

#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/math/tac_math_unit_test_helper.h"
#include "tac-std-lib/math/tac_matrix2.h"
#include "tac-std-lib/math/tac_matrix3.h"
#include "tac-std-lib/math/tac_vector2.h"
#include "tac-std-lib/math/tac_vector3.h"

void Tac::m2UnitTest()
{
  const m2 m{ 3, 3.2f,
              3.5f, 3.6f };
  const m2 minvExpected{ -9, 8,
                         8.75f, -7.5f };
  m2 minv{};
  bool invExists{};
  m.Invert( &invExists, &minv );
  TAC_ASSERT( invExists );
  AssertAboutEqual( minv, minvExpected );
}

void Tac::m3UnitTest()
{
  // inverse
  {
    const m3 m{ 0, 2, 2,
                1, 1, 2,
                2, 1, 2 };
    const m3 minvExpected{ 0, -1, 1,
                           1, -2, 1,
                           -0.5f, 2, -1 };
    m3 minv;
    TAC_ASSERT( m.Invert( &minv ) );
    AssertAboutEqual( minv, minvExpected );
  }

  // multiply
  {
    const m3 a{ 1, 2, 3,
                4, 5, 6,
                7, 8, 9 };
    const m3 b{ 11, 22, 33,
                44, 55, 66,
                77, 88, 99 };
    const m3 cExpected{ 330, 396, 462,
                        726, 891, 1056,
                        1122, 1386, 1650 };
    AssertAboutEqual( a * b, cExpected );
  }
}

void Tac::v3UnitTest()
{
  const v3 a{ 3, -3, 1 };
  const v3 b{ 4, 9, 2 };
  const v3 aCrossBExpected{ -15, -2, 39 };
  AssertAboutEqual( Cross( a, b ), aCrossBExpected );
}
