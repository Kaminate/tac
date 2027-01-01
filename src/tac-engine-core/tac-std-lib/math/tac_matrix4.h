#pragma once

#include "tac-std-lib/preprocess/tac_preprocessor.h"

namespace Tac
{
  struct v3;
  struct v4;
  struct m3;

  // Row-major order
  struct m4
  {
    float
      m00{ 1 }, m01{ 0 }, m02{ 0 }, m03{ 0 },
      m10{ 0 }, m11{ 1 }, m12{ 0 }, m13{ 0 },
      m20{ 0 }, m21{ 0 }, m22{ 1 }, m23{ 0 },
      m30{ 0 }, m31{ 0 }, m32{ 0 }, m33{ 1 };

    m4() = default;
    m4( const m3& );
    m4( float );
    m4( float, float, float, float,
        float, float, float, float,
        float, float, float, float,
        float, float, float, float );
    auto data() dynmc -> dynmc float*;
    auto data() const -> const float*;
    void Transpose();
    auto GetRow( int ) const -> v4;
    auto GetColumn( int ) const -> v4;
    void SetRow( int, const v4& );
    void SetColumn( int, const v4& );
    auto Determinant() const -> float;
    bool Decompose( v3* scale, v3* eulerRads, v3* translate ) const;

    auto operator()( int iRow, int iCol ) dynmc -> dynmc float&;
    auto operator()( int iRow, int iCol ) const -> const float&;
    auto operator[]( int ) dynmc -> dynmc float&;
    auto operator[]( int ) const -> const float&;
    void operator/= ( float );
    bool operator== ( const m4& ) const;
    explicit operator m3() const;

    struct ProjectionMatrixParams
    {
      float mNDCMinZ;
      float mNDCMaxZ;
      float mViewSpaceNear;
      float mViewSpaceFar;
      float mAspectRatio;
      float mFOVYRadians;
    };

    struct OrthographicMatrixParams
    {
      float mNDCMinZ;
      float mNDCMaxZ;
      float mViewSpaceNear;
      float mViewSpaceFar;
      float mOrthoW;
      float mOrthoH;
    };

    static auto FromRows( const v4&, const v4&, const v4&, const v4& ) -> m4;
    static auto FromColumns( const v4&, const v4&, const v4&, const v4& ) -> m4;
    static auto Identity() -> m4;
    static auto Inverse( const m4&, bool* resultExists ) -> m4;
    static auto Scale( const v3& ) -> m4;
    static auto RotRadX( float ) -> m4;
    static auto RotRadY( float ) -> m4;
    static auto RotRadZ( float ) -> m4;
    static auto Transpose( m4 ) -> m4;
    static auto Translate( const v3& translate ) -> m4;
    static auto Transform( const v3& scale, const m3& rot, const v3& translate ) -> m4;
    static auto Transform( const v3& scale, const v3& eulerRads, const v3& translate ) -> m4;
    static auto TransformInverse( const v3& scale, const v3& eulerRads, const v3& translate ) -> m4;
    static auto View( const v3& camPos, const v3& camViewDir, const v3& camR, const v3& camU ) -> m4;
    static auto ViewInv( const v3& camPos, const v3& camViewDir, const v3& camR, const v3& camU ) -> m4;
    static auto ProjPerspective( float A, float B, float mFieldOfViewYRad, float mAspectRatio ) -> m4;
    static auto ProjPerspective( ProjectionMatrixParams ) -> m4;
    static auto ProjPerspectiveInv( ProjectionMatrixParams ) -> m4;
    static auto ProjPerspectiveInv( float A, float B, float mFieldOfViewYRad, float mAspectRatio ) -> m4;
    static auto ProjOrthographic( OrthographicMatrixParams ) -> m4;
    static auto ProjOrthographicInv( OrthographicMatrixParams ) -> m4;
  };

  auto operator * ( const m4&, const v4& ) -> v4;
  auto operator * ( const m4&, const m4& ) -> m4;

} // namespace Tac

