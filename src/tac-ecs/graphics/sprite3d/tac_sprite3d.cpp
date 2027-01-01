#include "tac_sprite3d.h" // self-inc

#include "tac-ecs/component/tac_component_registration.h"
#include "tac-ecs/entity/tac_entity.h"
#include "tac-ecs/graphics/tac_graphics.h"
#include "tac-engine-core/graphics/ui/imgui/tac_imgui.h"
#include "tac-engine-core/assetmanagers/tac_texture_asset_manager.h"
#include "tac-std-lib/error/tac_error_handling.h"
#include "tac-std-lib/meta/tac_meta.h"
#include "tac-std-lib/meta/tac_meta_composite.h"

namespace Tac
{
  TAC_META_REGISTER_COMPOSITE_BEGIN( Sprite3D );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mTexturePath );
  TAC_META_REGISTER_COMPOSITE_END( Sprite3D );

  // -----------------------------------------------------------------------------------------------

  static void Sprite3DDebugImgui( Component* component )
  {
    Sprite3D* sprite{ ( Sprite3D* )component };
    ImGuiText( "Texture Path: %s", sprite->mTexturePath.empty() ? "<n/a>" : sprite->mTexturePath.c_str() );
    static Errors sImGuiErrors;
    if( ImGuiButton( "Change Texture" ) )
      if( const AssetPathStringView newPath{ AssetOpenDialog( sImGuiErrors ) }; !newPath.empty() )
        sprite->mTexturePath = newPath;
    if( sImGuiErrors )
      ImGuiText( sImGuiErrors.ToString() );
    if( !sprite->mTexturePath.empty() )
    {
      const Render::TextureHandle hTex{ TextureAssetManager::GetTexture( sprite->mTexturePath, sImGuiErrors ) };
      if( hTex.IsValid() )
      {
        const v3i texSize{ TextureAssetManager::GetTextureSize( sprite->mTexturePath, sImGuiErrors ) };
        const float aspect{texSize.x / (float)texSize.y};
        ImGuiImage( hTex, v2( 100 * aspect, 100 ) );
      }
    }
  }

  auto Sprite3D::GetEntry() const -> const ComponentInfo* { return ComponentRegistration< Sprite3D >::GetInfo(); }

	auto Sprite3D::GetSprite3D( const Entity* entity ) -> const Sprite3D* { return ComponentRegistration< Sprite3D >::Get( entity ); }

	auto Sprite3D::GetSprite3D( dynmc Entity* entity ) -> dynmc Sprite3D* { return ComponentRegistration< Sprite3D >::Get( entity ); }

	void Sprite3D::RegisterComponent()
	{
    ComponentRegistration< Sprite3D >::Register<
      []( World* world ) -> auto& { return Graphics::From( world )->mSprite3Ds; } >(
      {
        .mName               { "Sprite3D" },
        .mDebugImguiFn       { Sprite3DDebugImgui },
        .mNetVarRegistration { .mNetMembers { NetMembers::AllSet() } },
      } );
	}

} // namespace Tac

