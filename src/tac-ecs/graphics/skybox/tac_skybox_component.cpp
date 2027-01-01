#include "tac_skybox_component.h" // self-inc

#include "tac-ecs/entity/tac_entity.h"
#include "tac-ecs/component/tac_component_registration.h"
#include "tac-ecs/graphics/tac_graphics.h"
#include "tac-std-lib/meta/tac_meta_composite.h"
#include "tac-std-lib/string/tac_string_meta.h"

namespace Tac
{
  TAC_META_REGISTER_COMPOSITE_BEGIN( Skybox );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mSkyboxDir );
  TAC_META_REGISTER_COMPOSITE_END( Skybox );

	auto Skybox::GetEntry() const -> const ComponentInfo* { return ComponentRegistration< Skybox >::GetInfo(); }

	auto Skybox::GetSkybox( const Entity* entity ) -> const Skybox*
	{
		return ComponentRegistration< Skybox >::Get( entity );
	}

	auto Skybox::GetSkybox( dynmc Entity* entity ) -> dynmc Skybox*
	{
		return ComponentRegistration< Skybox >::Get( entity );
	}

	void Skybox::RegisterComponent()
	{
    ComponentRegistration< Skybox >::Register<
      []( World* world ) -> auto& { return Graphics::From( world )->mSkyboxes; } >(
      {
        .mName       { "Skybox" },
        //sRegistryEntry->mNetVars = ComponentSkyboxBits;
        //sRegistryEntry->mDebugImguiFn = SkyboxDebugImgui;
        //sRegistryEntry->mSaveFn = SaveSkyboxComponent;
        //sRegistryEntry->mLoadFn = LoadSkyboxComponent;
      } );
	}

} // namespace Tac

