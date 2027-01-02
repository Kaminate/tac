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
  static const ComponentInfo* sComponentInfo;

  TAC_META_REGISTER_COMPOSITE_BEGIN( Sprite3D );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mTexturePath );
  TAC_META_REGISTER_COMPOSITE_END( Sprite3D );

  // -----------------------------------------------------------------------------------------------

  static void Sprite3DDebugImgui( Component* component )
  {
    Sprite3D* sprite{ ( Sprite3D* )component };
    ImGuiTextFmt( "Texture Path: %s", sprite->mTexturePath.empty() ? "<n/a>" : sprite->mTexturePath.c_str() );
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

  auto Sprite3D::GetInfo() -> const ComponentInfo* { return sComponentInfo; }

	void Sprite3D::RegisterComponent()
	{
    sComponentInfo = Tac::RegisterComponent< Sprite3D >(
      {
        .mName         { "Sprite3D" },
        .mGetPool      { []( World* world ) -> auto& { return Graphics::From( world )->mSprite3Ds; } },
        .mDebugImguiFn { Sprite3DDebugImgui },
        .mNetMembers   { NetMembers::AllSet() },
      } );
	}

} // namespace Tac

