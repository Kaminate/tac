#pragma once

namespace Tac
{
  struct v2;

  // Row-major order
  struct m2
  {
    float
      m00{ 1 }, m01{ 0 },
      m10{ 0 }, m11{ 1 };

    m2() = default;
    m2( float mm00, float mm01,
        float mm10, float mm11 );
    auto data() -> float*;
    auto data() const -> const float*;
    auto operator()( int iRow, int iCol ) -> float&;
    auto operator()( int iRow, int iCol ) const -> float;
    auto operator[]( int ) -> float&;
    auto operator[]( int ) const -> float;
    auto operator*= (float) -> m2&;
    auto Determinant() const -> float;
    void         Transpose();
    void         Invert(bool*, m2*) const;
    static auto Identity() -> m2;
  };

  auto operator* (float, const m2& ) -> m2;
  auto operator* (const m2&, float ) -> m2;
  auto operator* (const m2&, const v2& ) -> v2;

  void m2UnitTest();
} // namespace Tac

