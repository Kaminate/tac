#include "tac_model_asset_manager.h" // self-inc

#include "tac-engine-core/assetmanagers/gltf/tac_model_asset_loader_gltf.h"
#include "tac-engine-core/assetmanagers/obj/tac_model_asset_loader_obj.h"
#include "tac-engine-core/asset/tac_asset.h"
#include "tac-engine-core/assetmanagers/tac_mesh.h"
#include "tac-engine-core/assetmanagers/tac_model_asset_manager_backend.h"
#include "tac-std-lib/memory/tac_memory.h"
#include "tac-std-lib/containers/tac_map.h"


namespace Tac
{
  static Map< HashValue, Mesh* >   sMeshMap;

  static auto GetModelHash( const ModelAssetManager::Params& params ) -> HashValue
  {
    return Hash( Hash( ( StringView )params.mPath ), ( HashValue )params.mModelIndex );
  }

  // -----------------------------------------------------------------------------------------------
  
  auto ModelAssetManager::GetMesh( Params params, Errors& errors ) -> Mesh*
  {
    if ( params.mPath.empty() )
      return nullptr;

    const HashValue hashedValue{ GetModelHash( params ) };

    if( auto it { sMeshMap.Find( hashedValue ) }; it != sMeshMap.end() )
    {
      auto& [_, mesh] { *it};
      return mesh;
    }

    const StringView pathExt{ params.mPath.GetFileExtension() };
    const MeshLoadFunction meshLoadFunction { ModelLoadFunctionFind( pathExt ) };
    TAC_RAISE_ERROR_IF_RETURN( !meshLoadFunction,
                               String() + "Unknown model file type " + pathExt + " ( " + params.mPath + " )" );

    TAC_DECL_RET( dynmc CPUMesh cpuMesh{ meshLoadFunction( params, errors ) } );

    Mesh* mesh{ TAC_NEW Mesh( Tac::move( cpuMesh ) ) };
    sMeshMap[ hashedValue ] = mesh;

    return mesh;
  }

  void ModelAssetManager::Init()
  {
    WavefrontObj::Init();
    GltfLoaderInit();
  }

  void ModelAssetManager::Uninit()
  {
    for( auto& [_, mesh ] : sMeshMap )
    {
      mesh->ClearBuffers();
      TAC_DELETE mesh;
    }

    sMeshMap = {};
  }


} // namespace Tac
