#include "tac_gltf.h" // self-inc

#include "tac-engine-core/framememory/tac_frame_memory.h"

auto Tac::glTF_ResultToString( const cgltf_result parseResult ) -> const char*
{
  const char* results[]
  {
    "cgltf_result_success",
    "cgltf_result_data_too_short",
    "cgltf_result_unknown_format",
    "cgltf_result_invalid_json",
    "cgltf_result_invalid_gltf",
    "cgltf_result_invalid_options",
    "cgltf_result_file_not_found",
    "cgltf_result_io_error",
    "cgltf_result_out_of_memory",
  };
  return results[ parseResult ];
}

auto Tac::glTF_AttributeFromTac( const Render::Attribute attributeType ) -> cgltf_attribute_type
{
  switch( attributeType )
  {
    case Render::Attribute::Position:   return cgltf_attribute_type_position;
    case Render::Attribute::Normal:     return cgltf_attribute_type_normal;
    case Render::Attribute::Texcoord:   return cgltf_attribute_type_texcoord;
    case Render::Attribute::Color:      return cgltf_attribute_type_color;
    case Render::Attribute::BoneIndex:  return cgltf_attribute_type_joints;
    case Render::Attribute::BoneWeight: return cgltf_attribute_type_weights;
    case Render::Attribute::Tangent:    return cgltf_attribute_type_tangent;
    default: TAC_ASSERT_INVALID_CASE( attributeType ); return cgltf_attribute_type_invalid;
  }
}

auto Tac::glTF_CallHelper( const cgltf_result fnResult, const char* fnName, const char* fnArgs ) -> String
{
  String msg;
  msg += fnName;
  msg += "( ";
  msg += fnArgs;
  msg += " )";
  msg += " returned ";
  msg += glTF_ResultToString( fnResult ) ;
  return msg;
}

auto Tac::glTF_FindAttribute( const cgltf_primitive* prim, const cgltf_attribute_type type ) -> const cgltf_attribute*
{
  for( int iAttrib{}; iAttrib < ( int )prim->attributes_count; ++iAttrib )
    if( cgltf_attribute* gltfVertAttributeCurr{ &prim->attributes[ iAttrib ] };
        gltfVertAttributeCurr->type == type )
      return gltfVertAttributeCurr;
  return nullptr;
}

