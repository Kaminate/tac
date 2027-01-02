#pragma once

namespace Tac
{
  // tac_test_string.cpp
  void StringUnitTest();

  // tac_test_containers.cpp
  void MemoryUnitTest();
  void ListUnitTest();
  void ForwardListUnitTest();
  void MapUnitTest();
  void SetUnitTest();
  void FifoQueueUnitTest();
  void VectorUnitTest();

  // tac_test_frame_memory.cpp
  void FrameMemoryUnitTest();

  // tac_test_serialization.cpp
  void StreamUnitTest();
  void JsonStringUnitTest();
  void JsonUnitTest();

  // tac_test_math.cpp
  void m2UnitTest();
  void m3UnitTest();
  void m4UnitTest();
  void v3UnitTest();

  // tac_test_meta.cpp
  void MetaVarUnitTest();
  void MetaCompositeUnitTest();
  void MetaFloatUnitTest();
  void MetaFnSigUnitTest();
  void MetaFnUnitTest();

  // tac_test_rhi.cpp
  void IdCollectionUnitTest();

  // tac_test_wavefront_obj.cpp
  void WavefrontObjUnitTest();
  void MeshUnitTest();

  // tac_test_prefab.cpp
  void PrefabUnitTest();

  // tac_test_components.cpp
  void ComponentJsonUnitTest();
  void EntityDiffUnitTest();
  void ComponentPoolUnitTest();

  // tac_test_entity.cpp
  void EntityParentUnitTest();

  // tac_test_scene_bvh.cpp
  void SceneBVHUnitTest();
}
