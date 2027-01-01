#include "tac_tests.h"

#include "tac-ecs/renderpass/jpptpresentation/tac_jppt_BVH.h"
#include "tac-engine-core/assetmanagers/tac_mesh.h"
#include "tac-std-lib/containers/tac_vector.h"
#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/math/tac_math.h"

namespace Tac
{
  struct TestHit
  {
    float mDistance { -1 };
    int   mInstance { -1 };
    int   mTri      { -1 };
  };

  struct TestInstance
  {
    const CPUMesh* mCPUMesh   {}; // not owned
    m4             mTransform {};
  };

  static auto RandomPoint( float radius ) -> v3
  {
    return { RandomFloatBetween( -radius, radius ),
             RandomFloatBetween( -radius, radius ),
             RandomFloatBetween( -radius, radius ) };
  }

  static auto MakeTriangleSoup( int nTris ) -> CPUMesh
  {
    CPUMesh meshData;
    for( int iTri{}; iTri < nTris; ++iTri )
    {
      const v3 center{ RandomPoint( 1 ) };
      for( int iVert{}; iVert < 3; ++iVert )
      {
        meshData.mIndexes.push_back( meshData.mPositions.size() );
        meshData.mPositions.push_back( v4( center + RandomPoint( 0.4f ), 1 ) );
      }
    }
    return meshData;
  }

  static auto GetWorldspaceTriangle( const TestInstance& instance, int iTri ) -> Triangle
  {
    Triangle triangle;
    for( int iVert{}; iVert < 3; ++iVert )
    {
      const CPUMesh& cpuMesh{ *instance.mCPUMesh };
      const v4 p{ cpuMesh.mPositions[ cpuMesh.mIndexes[ iTri * 3 + iVert ] ] };
      triangle[ iVert ] = ( instance.mTransform * p ).xyz();
    }
    return triangle;
  }

  static auto BruteForce( const Vector< TestInstance >& instances, const Ray& ray ) -> TestHit
  {
    TestHit result;
    for( int iInstance{}; iInstance < instances.size(); ++iInstance )
    {
      for( int iTri{}; iTri < instances[ iInstance ].mCPUMesh->GetTriangleCount(); ++iTri )
      {
        const RayTriangle hit( ray, GetWorldspaceTriangle( instances[ iInstance ], iTri ) );
        if( hit.mValid && ( result.mInstance < 0 || hit.mT < result.mDistance ) )
          result = TestHit{ .mDistance{ hit.mT }, .mInstance{ iInstance }, .mTri{ iTri } };
      }
    }
    return result;
  }

  // Compares raycasting against 1 mesh, like the editor does, to testing every triangle
  static void TestMeshRaycast( const TestInstance& instance )
  {
    Vector< TestInstance > instances;
    instances.push_back( instance );

    int nHits{};
    const int nRays{ 500 };
    for( int iRay{}; iRay < nRays; ++iRay )
    {
      const v3 target{ ( instance.mTransform * v4( RandomPoint( 1.5f ), 1 ) ).xyz() };
      const v3 origin{ RandomPoint( 8 ) };
      const Ray ray{ .mOrigin{ origin }, .mDirection{ Normalize( target - origin ) } };
      const TestHit expected{ BruteForce( instances, ray ) };
      const MeshRaycast::Result actual{ instance.mCPUMesh->Raycast_worldspace( ray, instance.mTransform ) };
      TAC_ASSERT( actual.IsValid() == ( expected.mInstance >= 0 ) );
      if( !actual.IsValid() )
        continue;

      ++nHits;
      TAC_ASSERT( actual.mTriIdx == expected.mTri );
      TAC_ASSERT( Abs( actual.mT - expected.mDistance ) < 1e-3f );
    }

    // Make sure that this tested something
    TAC_ASSERT( nHits > nRays / 10 );
    TAC_ASSERT( nHits < nRays * 9 / 10 );
  }

  static void TestInstanceBounds( const SceneBVH& sceneBVH, const Vector< TestInstance >& instances )
  {
    TAC_ASSERT( sceneBVH.GetInstanceCount() == instances.size() );
    for( int iInstance{}; iInstance < instances.size(); ++iInstance )
    {
      const TestInstance& instance{ instances[ iInstance ] };

      dynmc v3 expectedMini( 1e10f );
      dynmc v3 expectedMaxi( -1e10f );
      for( const v4& p : instance.mCPUMesh->mPositions )
      {
        const v3 p_world{ ( instance.mTransform * p ).xyz() };
        for( int iAxis{}; iAxis < 3; ++iAxis )
        {
          expectedMini[ iAxis ] = Min( expectedMini[ iAxis ], p_world[ iAxis ] );
          expectedMaxi[ iAxis ] = Max( expectedMaxi[ iAxis ], p_world[ iAxis ] );
        }
      }

      SceneBVH::AABB bounds{sceneBVH.GetInstanceBounds( iInstance )};
      v3 mini{ bounds.mMini };
      v3 maxi{ bounds.mMaxi };

      // The bounds are of the transformed modelspace box, so they're only tight without a rotation
      const bool isRotated{ iInstance >= 2 };
      for( int iAxis{}; iAxis < 3; ++iAxis )
      {
        TAC_ASSERT( mini[ iAxis ] < expectedMini[ iAxis ] + 1e-3f );
        TAC_ASSERT( maxi[ iAxis ] > expectedMaxi[ iAxis ] - 1e-3f );
        TAC_ASSERT( isRotated || Abs( mini[ iAxis ] - expectedMini[ iAxis ] ) < 1e-3f );
        TAC_ASSERT( isRotated || Abs( maxi[ iAxis ] - expectedMaxi[ iAxis ] ) < 1e-3f );
      }
    }
  }
}

// Compares SceneBVH to testing every triangle
void Tac::SceneBVHUnitTest()
{
  const Mesh emptyMesh;

  // Nothing to hit
  {
    SceneBVH sceneBVH;
    sceneBVH.AddInstance( &emptyMesh, m4::Identity(), v4( 1, 1, 1, 1 ) );
    sceneBVH.Build();
    TAC_ASSERT( !sceneBVH.GetInstanceCount() );
    TAC_ASSERT( !sceneBVH.Intersect( Ray{ .mDirection{ 0, 0, 1 } } ).IsValid() );
    TAC_ASSERT( !emptyMesh.GetCPUMesh()->Raycast_modelspace( Ray{ .mDirection{ 0, 0, 1 } } ).IsValid() );
  }

  const m4 transforms[]
  {
    m4::Identity(),
    m4::Translate( v3( 3, 0, 0 ) ),
    m4::Transform( v3( 2, 0.5f, 1 ), v3( 0.3f, 1.1f, -0.7f ), v3( -3, 1, 2 ) ),
    m4::Transform( v3( 1, 1, 3 ), v3( -1.3f, 0.2f, 0.9f ), v3( 0, -4, -1 ) ),
    m4::Transform( v3( 0.5f, 0.5f, 0.5f ), v3( 0, 0.5f, 0 ), v3( 0, 3, -3 ) ),
  };

  // Fewer meshes than transforms, so that some instances share a mesh
  const int nMeshes{ 3 };
  Mesh meshes[ nMeshes ]; // pointed to by sceneBVH
  for( Mesh& mesh : meshes )
    mesh = Mesh( MakeTriangleSoup( 50 ) ); // the BVH must still work after being moved

  SceneBVH sceneBVH;
  sceneBVH.AddInstance( &emptyMesh, m4::Identity(), v4( -1, 0, 0, 1 ) ); // gets skipped
  sceneBVH.AddInstance( &meshes[ 0 ], m4::Transform( v3( 1, 0, 1 ), v3(), v3() ), v4( -1, 0, 0, 1 ) ); // flattened, also skipped

  Vector< TestInstance > instances;
  for( const m4& transform : transforms )
  {
    const int iInstance{ instances.size() };
    const Mesh& mesh{ meshes[ iInstance % nMeshes ] };
    sceneBVH.AddInstance( &mesh, transform, v4( ( float )iInstance, 0, 0, 1 ) );
    instances.push_back( TestInstance{ .mCPUMesh{ mesh.GetCPUMesh() }, .mTransform{ transform } } );
  }
  sceneBVH.Build();
  TestInstanceBounds( sceneBVH, instances );
  for( const TestInstance& instance : instances )
    TestMeshRaycast( instance );

  int nHits{};
  int nInstanceHits[ 5 ]{};
  const int nRays{ 5000 };
  for( int iRay{}; iRay < nRays; ++iRay )
  {
    // Aim near one of the instances, so that there are plenty of both hits and misses
    const m4& targetTransform{ instances[ iRay % instances.size() ].mTransform };
    const v3 target{ ( targetTransform * v4( RandomPoint( 1.5f ), 1 ) ).xyz() };
    const v3 origin{ RandomPoint( 8 ) };
    const v3 unitDir{ Normalize( target - origin ) };

    const TestHit expected{
      BruteForce( instances, Ray{ .mOrigin{ origin }, .mDirection{ unitDir } } ) };

    // Distances must be in worldspace units, even if the ray direction isn't normalized
    const SceneIntersection actual{
      sceneBVH.Intersect( Ray{ .mOrigin{ origin }, .mDirection{ unitDir * 7 } } ) };

    TAC_ASSERT( actual.IsValid() == ( expected.mInstance >= 0 ) );
    if( !actual.IsValid() || expected.mInstance < 0 )
      continue;

    ++nHits;
    ++nInstanceHits[ expected.mInstance ];
    TAC_ASSERT( actual.mInstanceIndex == expected.mInstance );
    TAC_ASSERT( actual.mTriangleIndex == expected.mTri );
    TAC_ASSERT( Abs( actual.mDistance - expected.mDistance ) < 1e-3f );

    const SceneSurface surface{ sceneBVH.GetSurface( actual ) };
    TAC_ASSERT( Distance( surface.mPosition_worldspace, origin + unitDir * expected.mDistance ) < 1e-3f );
    TAC_ASSERT( surface.mColor.x == ( float )expected.mInstance );

    const Triangle tri{ GetWorldspaceTriangle( instances[ expected.mInstance ], expected.mTri ) };
    const v3 triNormal{ Normalize( Cross( tri[ 1 ] - tri[ 0 ], tri[ 2 ] - tri[ 0 ] ) ) };
    TAC_ASSERT( Abs( Dot( surface.mUnitNormal_worldspace, triNormal ) ) > 0.999f );
  }

  // Make sure that this tested something
  TAC_ASSERT( nHits > nRays / 10 );
  TAC_ASSERT( nHits < nRays * 9 / 10 );
  for( const int nInstanceHit : nInstanceHits )
    TAC_ASSERT( nInstanceHit );
}
