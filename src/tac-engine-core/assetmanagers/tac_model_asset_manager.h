#pragma once

#include "tac-std-lib/error/tac_error_handling.h" // Errors
#include "tac-engine-core/asset/tac_asset.h" // AssetPathStringView
#include "tac-engine-core/assetmanagers/tac_mesh.h" // Mesh

namespace Tac
{
  struct ModelAssetManager
  {
    struct Params
    {
      //                         Path to a file on disk, such as a .gltf(preferred), .obj, or .fbx
      AssetPathStringView        mPath        {};

      //                         When the asset importer imports a model file, all of the
      //                         renderable objects in the file are linearized into an array, and
      //                         indexed by mModelIndex.
      int                        mModelIndex  {};
    };

    static void Init();
    static void Uninit();

    static auto GetMesh( Params, Errors& ) -> Mesh*;
  };

} // namespace Tac
