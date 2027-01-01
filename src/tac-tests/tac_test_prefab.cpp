#include "tac_tests.h"

#include "tac-ecs/entity/tac_entity.h"
#include "tac-ecs/tac_space.h"
#include "tac-ecs/world/tac_world.h"
#include "tac-std-lib/dataprocess/tac_json.h"
#include "tac-std-lib/dataprocess/tac_log.h"
#include "tac-std-lib/error/tac_assert.h"
#include "tac-std-lib/error/tac_error_handling.h"
#include "tac-std-lib/filesystem/tac_filesystem.h"

namespace Tac
{
  static String sWarnings;

  static void CollectWarnings( const StringView sv, const LogApi::Severity severity )
  {
    if( severity >= LogApi::kWarning )
      sWarnings += sv;
  }
}

// Every prefab loads without warnings, ie after renaming a member, the prefabs were updated too
void Tac::PrefabUnitTest()
{
  SpaceInit();
  LogApi::LogAddSink( CollectWarnings );

  Errors errors;
  const UTF8Paths paths{
    UTF8Path( TAC_TESTS_ASSETS_DIR ).IterateFiles( UTF8Path::IterateType::Recursive, errors ) };
  TAC_ASSERT_MSG( !errors, errors.ToString() );

  int prefabCount{};
  String failures;
  for( const UTF8Path& path : paths )
  {
    if( !path.ends_with( ".prefab" ) )
      continue;

    ++prefabCount;
    sWarnings.clear();

    const String fileContents{ path.LoadFilePath( errors ) };
    const Json json{ Json::Parse( fileContents, errors ) };
    TAC_ASSERT_MSG( !errors, path + "\n" + errors.ToString() );

    World world;
    EntityUUIDCounter uuidCounter;
    Entity* entity{ world.SpawnEntity( uuidCounter.AllocateNewUUID() ) };
    entity->Load( uuidCounter, json );

    // Saving and reloading doesn't change anything
    const Json saved{ entity->Save() };
    Entity* reloaded{ world.SpawnEntity( uuidCounter.AllocateNewUUID() ) };
    reloaded->Load( uuidCounter, saved );
    TAC_ASSERT_MSG( saved.Stringify() == reloaded->Save().Stringify(), path );

    // The uuid is assigned when spawning. It isn't saved, and a stale one in the file isn't loaded
    TAC_ASSERT( !saved.FindChild( "mEntityUUID" ) );
    Json stale{ saved };
    stale[ "mEntityUUID" ].SetNumber( 12345 );
    Entity* staleEntity{ world.SpawnEntity( uuidCounter.AllocateNewUUID() ) };
    const EntityUUID spawnedUUID{ staleEntity->mEntityUUID };
    staleEntity->Load( uuidCounter, stale );
    TAC_ASSERT( staleEntity->mEntityUUID == spawnedUUID );

    if( !sWarnings.empty() )
      failures += path + "\n" + sWarnings;
  }

  TAC_ASSERT( prefabCount > 0 );
  TAC_ASSERT_MSG( failures.empty(), failures );
}
