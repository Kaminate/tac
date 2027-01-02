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
    TAC_ASSERT( component );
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
      toChild->SetParent( this, kPreserveLocalTransform );
    }
  }

  bool Entity::SubtreeContains( const Entity* other ) const
  {
    for( ; other; other = other->mParent )
      if( other == this )
        return true;
    return false;
  }

  static auto ComputeWorldTransform( const Entity* entity ) -> m4
  {
    if( !entity )
      return m4::Identity();

    const RelativeSpace& space{ entity->mRelativeSpace };
    return ComputeWorldTransform( entity->mParent )
      * m4::Transform( space.mScale, space.mEulerRads, space.mPosition );
  }

  // Returns the relative space that keeps the entity in place once it's parented to newParent
  static auto ComputeRelativeSpace( const Entity* entity, const Entity* newParent ) -> RelativeSpace
  {
    const m4 oldParentTransform{ ComputeWorldTransform( entity->mParent ) };
    const m4 newParentTransform{ ComputeWorldTransform( newParent ) };

    bool newParentInverseValid{};
    const m4 newParentInverse{ m4::Inverse( newParentTransform, &newParentInverseValid ) };
    if( !newParentInverseValid )
      return entity->mRelativeSpace;

    const m4 oldLocalTransform{ m4::Transform(
        v3( 1, 1, 1 ), // temporarily remove scale
        entity->mRelativeSpace.mEulerRads,
        entity->mRelativeSpace.mPosition ) };

    const m4 newLocalTransform{ newParentInverse * oldParentTransform * oldLocalTransform };

    RelativeSpace result;
    if( !newLocalTransform.Decompose( &result.mScale, &result.mEulerRads, &result.mPosition ) )
      return entity->mRelativeSpace;

    for( int i{}; i < 3; ++i )
      result.mScale[ i ] *= entity->mRelativeSpace.mScale[ i ]; // restore temporarily removed scale
    return result;
  }

  void Entity::SetParent( Entity* newParent, ReparentMode mode )
  {
    if( newParent == mParent )
      return;

    TAC_ASSERT( !SubtreeContains( newParent ) ); // would make a loop

    if( mode == kPreserveWorldTransform )
      mRelativeSpace = ComputeRelativeSpace( this, newParent );

    if( mParent )
    {
      const int removed{ Erase( mParent->mChildren, this ) };
      TAC_ASSERT( removed == 1 );
    }

    mParent = newParent;

    if( newParent )
    {
      TAC_ASSERT( !Contains( newParent->mChildren, this ) );
      newParent->mChildren.push_back( this );
    }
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
        childEntity->SetParent( this, kPreserveLocalTransform );
      }
    }
  }

} // namespace Tac

