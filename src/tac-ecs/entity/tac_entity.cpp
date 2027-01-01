#include "tac_entity.h" // self-inc

#include "tac-ecs/component/tac_component.h"
#include "tac-ecs/component/tac_component_registry.h"
#include "tac-ecs/world/tac_world.h"
#include "tac-std-lib/algorithm/tac_algorithm.h"
#include "tac-std-lib/dataprocess/tac_json.h"
#include "tac-std-lib/dataprocess/tac_log.h"
#include "tac-std-lib/math/tac_math_meta.h"
#include "tac-std-lib/meta/tac_meta_composite.h"
#include "tac-std-lib/string/tac_string_meta.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h"
#include "tac-std-lib/error/tac_assert.h"

namespace Tac
{
  TAC_META_REGISTER_COMPOSITE_BEGIN( RelativeSpace );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mPosition );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mEulerRads );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mScale );
  TAC_META_REGISTER_COMPOSITE_END( RelativeSpace );

  TAC_META_REGISTER_COMPOSITE_BEGIN( Entity );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mEntityUUID );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mName );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mActive );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mStatic );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mInheritParentScale );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mRelativeSpace );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mWorldPosition );
  TAC_META_REGISTER_COMPOSITE_MEMBER( mWorldTransform );
  TAC_META_REGISTER_COMPOSITE_END( Entity );

  // -----------------------------------------------------------------------------------------------

  Entity::~Entity()
  {
    RemoveAllComponents();
    // Assert that the world no longer contains this entity?
  }

  void Entity::RemoveAllComponents()
  {
    for( Component* component : mComponents )
    {
      const ComponentInfo* entry { component->GetEntry() };
      entry->mDestroyFn( mWorld, component );
    }
    mComponents.Clear();
  }

  auto Entity::AddNewComponent( const ComponentInfo* entry ) -> Component*
  {
    TAC_ASSERT( entry );
    TAC_ASSERT( !HasComponent( entry ) );
    TAC_ASSERT( entry->mCreateFn );
    Component* component { entry->mCreateFn( mWorld ) };
    TAC_ASSERT( component );
    mComponents.Add( component );
    component->mEntity = this;
    return component;
  }

  auto Entity::GetComponent( const ComponentInfo* entry ) dynmc -> dynmc Component*
  {
    for( Component* component : mComponents )
      if( component->GetEntry() == entry )
        return component;
    return nullptr;
  }

  auto Entity::GetComponent( const ComponentInfo* entry ) const -> const Component*
  {
    for( const Component* component : mComponents )
      if( component->GetEntry() == entry )
        return component;
    return nullptr;
  }

  bool Entity::HasComponent( const ComponentInfo* entry ) const
  {
    return GetComponent( entry ) != nullptr;
  }

  void Entity::RemoveComponent( const ComponentInfo* entry )
  {
    Component* component { mComponents.Remove( entry ) };
    entry->mDestroyFn( mWorld, component );
  }

  void Entity::DeepCopy( const Entity& entity )
  {
    TAC_ASSERT( mWorld );
    TAC_ASSERT( entity.mWorld );
    TAC_ASSERT( mWorld != entity.mWorld );

    GetMetaType( entity ).Copy( { .mDst { this }, .mSrc { &entity } } );

    RemoveAllComponents();

    while( !mChildren.empty() )
      mWorld->KillEntity( mChildren.back() );

    for( const Component* oldComponent : entity.mComponents )
    {
      const ComponentInfo* entry{ oldComponent->GetEntry() };
      Component* newComponent { AddNewComponent( entry ) };
      newComponent->CopyFrom( oldComponent );
    }

    for( const Entity* fromChild : entity.mChildren )
    {
      Entity* toChild{ mWorld->SpawnEntity( fromChild->mEntityUUID ) };
      toChild->DeepCopy( *fromChild );
      AddChild( toChild );
    }
  }

  void Entity::AddChild( Entity* child )
  {
    TAC_ASSERT( !Contains( mChildren, child ) );
    TAC_ASSERT( child->mParent != this );
    TAC_ASSERT( !child->SubtreeContains( this ) ); // would make a loop
    child->Unparent();
    child->mParent = this;
    mChildren.push_back( child );
  }

  bool Entity::SubtreeContains( const Entity* other ) const
  {
    for( ; other; other = other->mParent )
      if( other == this )
        return true;
    return false;
  }

  void Entity::Unparent()
  {
    if( !mParent )
      return;

    for( int iChild {}; iChild < mParent->mChildren.size(); ++iChild )
    {
      if( mParent->mChildren[ iChild ] == this )
      {
        mParent->mChildren[ iChild ] = mParent->mChildren[ mParent->mChildren.size() - 1 ];
        mParent->mChildren.pop_back();
        break;
      }
    }

    mParent = nullptr;
    // todo: relative positioning
  }

  static auto GetEntityMeta( const Entity& entity ) -> const MetaCompositeType&
  {
    return ( const MetaCompositeType& )GetMetaType( entity );
  }

  // Members that Entity::Save and Entity::Load don't leave to the meta
  static auto GetEntityJsonOptions() -> MetaCompositeType::JsonOptions
  {
    MetaCompositeType::JsonOptions options;
    options.Skip( TAC_TYPESAFE_STRINGIFY_MEMBER( Entity, mEntityUUID ) );     // Runtime only, never saved
    options.Skip( TAC_TYPESAFE_STRINGIFY_MEMBER( Entity, mWorldPosition ) );  // Computed
    options.Skip( TAC_TYPESAFE_STRINGIFY_MEMBER( Entity, mWorldTransform ) ); // Computed
    options.Skip( TAC_TYPESAFE_STRINGIFY_MEMBER( Entity, mComponents ) );     // Handled by hand
    options.Skip( TAC_TYPESAFE_STRINGIFY_MEMBER( Entity, mChildren ) );       // Handled by hand
    return options;
  }

  Json Entity::Save()
  {
    Json entityJson;
    GetEntityMeta( *this ).JsonSerialize( &entityJson, this, GetEntityJsonOptions() );

    for( const Component* component : mComponents )
    {
      const ComponentInfo* entry { component->GetEntry() };
      Json& componentJson { entityJson[ "mComponents" ][ entry->mName ] };
      entry->mMetaType->JsonSerialize( &componentJson, component );
    }

    for( Entity* childEntity : mChildren )
      entityJson[ "mChildren" ].AddChild( childEntity->Save() );

    return entityJson;
  }

  void Entity::Load( EntityUUIDCounter& uuidCounter, const Json& prefabJson )
  {
    TAC_ASSERT_MSG( mEntityUUID != NullEntityUUID,
                    "This entity has not been spawned, and is therefore missing an ID" );

    GetEntityMeta( *this ).JsonDeserialize( &prefabJson, this, GetEntityJsonOptions() );

    if( const Json* componentsJson{ prefabJson.FindChild( "mComponents" ) } )
    {
      for( const auto& [ key, componentJson ] : componentsJson->mObjectChildrenMap )
      {
        if( const ComponentInfo* componentInfo{ ComponentInfo::Find( key.c_str() ) } )
        {
          Component* component{ AddNewComponent( componentInfo ) };
          componentInfo->mMetaType->JsonDeserialize( componentJson, component );
        }
        else
          LogApi::LogMessagePrintLine( String() + "Entity: unknown component \"" + key + "\"",
                                       LogApi::kWarning );
      }
    }

    if( const Json* childrenJson{ prefabJson.FindChild( "mChildren" ) } )
    {
      for( const Json* childJson : childrenJson->mArrayElements )
      {
        Entity* childEntity { mWorld->SpawnEntity( uuidCounter.AllocateNewUUID() ) };
        childEntity->Load( uuidCounter, *childJson );
        AddChild( childEntity );
      }
    }
  }

} // namespace Tac

