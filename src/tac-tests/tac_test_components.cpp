#include "tac_tests.h"

#include "tac-ecs/component/tac_component.h"
#include "tac-ecs/component/tac_component_registry.h"
#include "tac-ecs/entity/tac_entity.h"
#include "tac-ecs/graphics/light/tac_light.h"
#include "tac-ecs/graphics/tac_graphics.h"
#include "tac-ecs/net/tac_entity_diff.h"
#include "tac-ecs/physics/collider/tac_collider.h"
#include "tac-ecs/physics/tac_physics.h"
#include "tac-ecs/tac_space.h"
#include "tac-ecs/world/tac_world.h"
#include "tac-std-lib/dataprocess/tac_json.h"
#include "tac-std-lib/dataprocess/tac_serialization.h"
#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/error/tac_error_handling.h"
#include "tac-std-lib/meta/tac_meta_composite.h"

namespace Tac
{
  // Replaces every value in the json with a different one. Numbers and paths are also different from
  // each other, so that mixing up two members is noticed.
  static void ChangeValues( Json* json, const MetaType* metaType, int* counter )
  {
    const int i{ ++*counter };
    const String path{ String() + "assets/changed" + ToString( i ) + ".png" };
    const StringView typeName{ metaType ? metaType->GetName() : "" };
    switch( json->mType )
    {
      case JsonType::Number: json->SetNumber( i ); break;
      case JsonType::Bool:   json->SetBool( !json->mBoolean ); break;
      case JsonType::String:
        if( typeName == "Light::Type" )
          json->SetString( "kDirectional" );
        else if( typeName == "Collider::Type" )
          json->SetString( "kCapsule" );
        else
          json->SetString( path );
        break;
      case JsonType::Object:
        for( auto& [ _, child ] : json->mObjectChildrenMap )
          ChangeValues( child, nullptr, counter );
        break;
      case JsonType::Null: // Empty vectors
        if( typeName == "Vector<u8>" )
          *json->AddChild() = i;
        else if( typeName == "Vector<AssetPathString>" )
          *json->AddChild() = ( StringView )path;
        else
          TAC_ASSERT_CRITICAL( String() + "Don't know how to change a " + typeName );
        break;
      default: TAC_ASSERT_INVALID_CASE( json->mType ); break;
    }
  }

  static auto SpawnWith( World* world, EntityUUID uuid, const ComponentInfo* info ) -> Entity*
  {
    Entity* entity{ world->SpawnEntity( uuid ) };
    if( info )
      entity->AddNewComponent( info );
    return entity;
  }

  // Sends the difference between the worlds to the client, returning the byte count
  static auto SendDiff( World* oldWorld, World* newWorld, World* clientWorld ) -> int
  {
    WriteStream writer;
    EntityDiffAPI::Write( WorldsToDiff{ .mOldWorld{ oldWorld }, .mNewWorld{ newWorld } }, &writer );

    ReadStream reader{ .mBytes{ ( const char* )writer.Data(), writer.Size() } };
    Errors errors;
    EntityDiffAPI::Read( clientWorld, &reader, errors );
    TAC_ASSERT_MSG( !errors, errors.ToString() );
    TAC_ASSERT( reader.mIndex == writer.Size() ); // Read everything that was written
    return writer.Size();
  }

  static void TestEntityDiff( const ComponentInfo* info )
  {
    const EntityUUID unchanged        { ( EntityUUID )1 };
    const EntityUUID deleted          { ( EntityUUID )2 };
    const EntityUUID componentAdded   { ( EntityUUID )3 };
    const EntityUUID componentRemoved { ( EntityUUID )4 };
    const EntityUUID created          { ( EntityUUID )5 };
    const EntityUUID createdEmpty     { ( EntityUUID )6 };

    World oldWorld;
    SpawnWith( &oldWorld, unchanged, info );
    SpawnWith( &oldWorld, deleted, info );
    SpawnWith( &oldWorld, componentAdded, nullptr );
    SpawnWith( &oldWorld, componentRemoved, info );

    World clientWorld;
    clientWorld.DeepCopy( oldWorld );

    World newWorld;
    newWorld.DeepCopy( oldWorld );
    newWorld.KillEntity( deleted );
    newWorld.FindEntity( componentAdded )->AddNewComponent( info );
    newWorld.FindEntity( componentRemoved )->RemoveComponent( info );
    SpawnWith( &newWorld, created, info );
    SpawnWith( &newWorld, createdEmpty, nullptr );

    SendDiff( &oldWorld, &newWorld, &clientWorld );

    TAC_ASSERT( !clientWorld.FindEntity( deleted ) );
    TAC_ASSERT( clientWorld.mEntities.size() == newWorld.mEntities.size() );
    for( Entity* entity : newWorld.mEntities )
    {
      Entity* clientEntity{ clientWorld.FindEntity( entity->mEntityUUID ) };
      TAC_ASSERT( clientEntity );
      for( const ComponentInfo& other : ComponentInfo::Iterate() )
        TAC_ASSERT( clientEntity->HasComponent( &other ) == entity->HasComponent( &other ) );
    }

    // The client has caught up, so there's nothing left to send except for the 3 counts
    // ( deleted, created, modified )
    TAC_ASSERT( SendDiff( &clientWorld, &newWorld, &clientWorld ) == 3 * sizeof( EntityCount ) );
  }
}

// Every member of every component survives Entity::Save -> text -> Entity::Load
void Tac::ComponentJsonUnitTest()
{
  SpaceInit();

  int componentCount{};
  for( const ComponentInfo& info : ComponentInfo::Iterate() )
  {
    ++componentCount;

    World world;
    EntityUUIDCounter uuidCounter;
    Entity* entity{ SpawnWith( &world, uuidCounter.AllocateNewUUID(), &info ) };

    Json json{ entity->Save() };
    Json& componentJson{ json[ "mComponents" ][ info.mName ] };
    const MetaCompositeType* metaType{ ( const MetaCompositeType* )info.mMetaType };
    int counter{ 100 }; // Bigger than most defaults, and still fits in a u8
    for( int i{}; i < metaType->GetMemberCount(); ++i )
    {
      const MetaMember& member{ metaType->GetMember( i ) };
      const String name{ String() + info.mName + "." + member.mName };
      TAC_ASSERT_MSG( componentJson.HasChild( member.mName ), name );
      Json& memberJson{ componentJson[ member.mName ] };
      const String before{ memberJson.Stringify() };
      ChangeValues( &memberJson, member.mMetaType, &counter );
      TAC_ASSERT_MSG( memberJson.Stringify() != before, name );
    }

    const String text{ json.Stringify() };
    Errors errors;
    const Json parsed{ Json::Parse( text, errors ) };
    TAC_ASSERT_MSG( !errors, errors.ToString() );

    Entity* loaded{ world.SpawnEntity( uuidCounter.AllocateNewUUID() ) };
    loaded->Load( uuidCounter, parsed );
    TAC_ASSERT_MSG( loaded->HasComponent( &info ), info.mName );
    const String reloadedText{ loaded->Save().Stringify() };
    TAC_ASSERT_MSG( reloadedText == text,
                    String() + info.mName + "\nexpected " + text + "\ngot " + reloadedText );
  }

  TAC_ASSERT( componentCount > 0 );
}

// Applying the difference between two worlds to a copy of the old one gives the new one
//
// This only covers entities and components being added and removed, using the components which
// don't send any members. Changed members can't be tested until MetaType::Read and
// MetaType::Write are implemented. No type overrides them yet, so they assert.
void Tac::EntityDiffUnitTest()
{
  SpaceInit();

  int testedCount{};
  for( const ComponentInfo& info : ComponentInfo::Iterate() )
  {
    const NetVarRegistration& net{ info.mNetVarRegistration };
    TAC_ASSERT_MSG( net.mMetaType, info.mName );
    if( net.mNetMembers.Empty() || !net.mMetaType->GetMemberCount() )
    {
      TestEntityDiff( &info );
      ++testedCount;
    }
  }

  TAC_ASSERT( testedCount > 0 );
}

// Inactive entities are skipped, unless asked for
void Tac::ComponentPoolUnitTest()
{
  SpaceInit();

  World world;
  const ComponentPool< Light >& lights{ Graphics::From( &world )->mLights };
  for( [[maybe_unused]] Light* _ : lights.Iterate() )
    TAC_ASSERT_INVALID_CODE_PATH;
  TAC_ASSERT( !lights.FindAny() );

  const int n{ 3 };
  Entity* entities[ n ];
  for( int i{}; i < n; ++i )
    entities[ i ] = SpawnWith( &world, ( EntityUUID )( i + 1 ), ComponentInfo::Find( "Light" ) );

  // Every combination, so that the skipped ones are at the start, middle, and end
  for( int activeBits{}; activeBits < ( 1 << n ); ++activeBits )
  {
    int activeCount{};
    for( int i{}; i < n; ++i )
      activeCount += entities[ i ]->mActive = activeBits & ( 1 << i );

    int defaultCount{};
    for( Light* light : lights.Iterate() )
    {
      TAC_ASSERT( light->mEntity->mActive );
      ++defaultCount;
    }
    TAC_ASSERT( defaultCount == activeCount );

    int allCount{};
    for( [[maybe_unused]] Light* _ : lights.Iterate( kIterateIncludeInactive ) )
      ++allCount;
    TAC_ASSERT( allCount == n );

    TAC_ASSERT( ( lights.FindAny() != nullptr ) == ( activeCount > 0 ) );
  }

  // Inactive colliders don't fall
  const ComponentInfo* colliderInfo{ ComponentInfo::Find( "Collider" ) };
  Entity* falling{ SpawnWith( &world, ( EntityUUID )10, colliderInfo ) };
  Entity* frozen{ SpawnWith( &world, ( EntityUUID )11, colliderInfo ) };
  frozen->mActive = false;
  Physics::GetSystem( &world )->Integrate();
  TAC_ASSERT( falling->mRelativeSpace.mPosition.y < 0 );
  TAC_ASSERT( frozen->mRelativeSpace.mPosition.y == 0 );
}
