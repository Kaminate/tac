#include "tac_tests.h"

#include "tac-ecs/entity/tac_entity.h"
#include "tac-ecs/tac_space.h"
#include "tac-ecs/world/tac_world.h"
#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/math/tac_math.h"

namespace Tac
{
  static auto GetWorldTransform( World* world, const Entity* entity ) -> m4
  {
    world->ComputeTransformsRecursively();
    return entity->mWorldTransform;
  }

  static void AssertNear( const m4& a, const m4& b )
  {
    for( int i{}; i < 16; ++i )
      TAC_ASSERT( Abs( a[ i ] - b[ i ] ) < 0.001f );
  }
}

// Changing the parent doesn't move the entity, unless asked to preserve the local transform
void Tac::EntityParentUnitTest()
{
  SpaceInit();

  World world;
  EntityUUIDCounter uuidCounter;
  const auto Spawn{ [ & ]( RelativeSpace space )
  {
    Entity* entity{ world.SpawnEntity( uuidCounter.AllocateNewUUID() ) };
    entity->mRelativeSpace = space;
    return entity;
  } };

  const float quarter{ kPi / 2 };
  Entity* grandparent{ Spawn( { .mPosition{ 10, 0, 0 }, .mEulerRads{ .1f, .2f, .3f }, .mScale{ 2, 2, 2 } } ) };
  Entity* parent{ Spawn( { .mPosition{ 1, 2, 3 }, .mEulerRads{ -1, 2, .5f }, .mScale{ 3, 3, 3 } } ) };
  Entity* mirrored{ Spawn( { .mPosition{ 4, 5, 6 }, .mEulerRads{ 1, 1, 1 }, .mScale{ -2, 2, 2 } } ) };
  Entity* steep{ Spawn( { .mEulerRads{ .3f, quarter, .7f } } ) }; // Gimbal lock

  // Preserving the local transform moves the entity along with its new parent
  const RelativeSpace parentSpace{ parent->mRelativeSpace };
  parent->SetParent( grandparent, Entity::kPreserveLocalTransform );
  TAC_ASSERT( parent->mParent == grandparent );
  TAC_ASSERT( grandparent->mChildren.size() == 1 && grandparent->mChildren[ 0 ] == parent );
  TAC_ASSERT( parent->mRelativeSpace.mPosition == parentSpace.mPosition );
  TAC_ASSERT( parent->mRelativeSpace.mEulerRads == parentSpace.mEulerRads );
  TAC_ASSERT( parent->mRelativeSpace.mScale == parentSpace.mScale );

  const RelativeSpace childSpaces[]
  {
    {},
    { .mPosition{ -3, 7, 1 }, .mEulerRads{ .4f, 2.5f, -2 }, .mScale{ 1, 2, 3 } },
    { .mPosition{ 1, 1, 1 }, .mEulerRads{ .5f, -quarter, 1 }, .mScale{ -1, 2, 1 } },
    { .mPosition{ 1, 1, 1 }, .mScale{ 1, 0, 1 } },
  };

  for( const RelativeSpace& childSpace : childSpaces )
  {
    Entity* child{ Spawn( childSpace ) };
    const m4 before{ GetWorldTransform( &world, child ) };
    Entity* const newParents[]{ parent, mirrored, steep, grandparent, nullptr };
    for( Entity* newParent : newParents )
    {
      child->SetParent( newParent );
      TAC_ASSERT( child->mParent == newParent );
      AssertNear( GetWorldTransform( &world, child ), before );
    }
    for( const Entity* oldParent : { parent, mirrored, steep } )
      TAC_ASSERT( oldParent->mChildren.empty() );
  }

  // Removing a child keeps the order of its siblings, whether it's unparented or killed
  Entity* family{ Spawn( {} ) };
  Entity* siblings[ 4 ];
  for( Entity*& sibling : siblings )
  {
    sibling = Spawn( {} );
    sibling->SetParent( family );
  }
  siblings[ 0 ]->SetParent( nullptr );
  world.KillEntity( siblings[ 1 ] );
  TAC_ASSERT( family->mChildren.size() == 2 );
  TAC_ASSERT( family->mChildren[ 0 ] == siblings[ 2 ] && family->mChildren[ 1 ] == siblings[ 3 ] );

  // With an uneven scale the rotation is approximate, but the position is still exact
  Entity* uneven{ Spawn( { .mPosition{ 1, 0, 0 }, .mEulerRads{ 0, 0, 1 }, .mScale{ 1, 5, 1 } } ) };
  Entity* child{ Spawn( childSpaces[ 1 ] ) };
  child->SetParent( uneven );
  world.ComputeTransformsRecursively();
  for( int i{}; i < 3; ++i )
    TAC_ASSERT( Abs( child->mWorldPosition[ i ] - childSpaces[ 1 ].mPosition[ i ] ) < 0.001f );

  // Nothing sensible can be done for a flattened parent, so the relative space is left alone
  Entity* flat{ Spawn( { .mScale{ 1, 0, 1 } } ) };
  Entity* flatChild{ Spawn( childSpaces[ 1 ] ) };
  flatChild->SetParent( flat );
  TAC_ASSERT( flatChild->mParent == flat );
  TAC_ASSERT( flatChild->mRelativeSpace.mPosition == childSpaces[ 1 ].mPosition );
  TAC_ASSERT( flatChild->mRelativeSpace.mScale == childSpaces[ 1 ].mScale );
}
