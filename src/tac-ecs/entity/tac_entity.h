#pragma once

#include "tac-ecs/tac_space_types.h"
#include "tac-ecs/tac_space.h"
#include "tac-ecs/component/tac_components.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h"
#include "tac-std-lib/math/tac_vector3.h"
#include "tac-std-lib/containers/tac_vector.h"
#include "tac-std-lib/math/tac_matrix4.h"
#include "tac-std-lib/string/tac_string.h"

namespace Tac { struct Json; }

namespace Tac
{
  struct RelativeSpace
  {
    v3 mPosition  {};
    v3 mEulerRads {};
    v3 mScale     { 1, 1, 1 };
  };

  struct Entity
  {
    enum ReparentMode
    {
      kPreserveWorldTransform, // Doesn't move in the world, mRelativeSpace changes
      kPreserveLocalTransform, // mRelativeSpace is unchanged, so it may move in the world
    };

    ~Entity();

    auto GetComponent( const ComponentInfo* ) dynmc -> dynmc Component*;
    auto GetComponent( const ComponentInfo* ) const -> const Component*;
    bool HasComponent( const ComponentInfo* ) const;
    auto AddNewComponent( const ComponentInfo* ) -> Component*;
    void RemoveComponent( const ComponentInfo* );

    // ie GetComponent< Light >(). These use static_cast so that T must be a complete type
    template< typename T > auto GetComponent() dynmc -> dynmc T* { return static_cast< dynmc T* >( GetComponent( T::GetInfo() ) ); }
    template< typename T > auto GetComponent() const -> const T* { return static_cast< const T* >( GetComponent( T::GetInfo() ) ); }
    template< typename T > auto AddNewComponent() -> T*          { return static_cast< T* >( AddNewComponent( T::GetInfo() ) ); }

    void RemoveAllComponents();
    void DeepCopy( const Entity& );
    void SetParent( Entity*, ReparentMode = kPreserveWorldTransform );
    bool SubtreeContains( const Entity* ) const;
    Json Save();
    void Load( EntityUUIDCounter&, const Json& );

    Entity*           mParent             {};
    Vector< Entity* > mChildren           {};
    World*            mWorld              {};
    EntityUUID        mEntityUUID         { NullEntityUUID };
    Components        mComponents         {};


    //                Position / Rotation / Scale of the entity relative to its parent.
    //                Used to construct mWorldPosition and mWorldTransform
    RelativeSpace     mRelativeSpace      {};

    bool              mActive             { true };
    bool              mStatic             {};

    //                Position of this entity in worldspace.
    //                Computed automatically during the hierarchical world traversl.
    v3                mWorldPosition      {};

    //                World transformation matrix ( aka world matrix ) of this entity.
    //                Computed automatically during the hierarchical world traversl.
    m4                mWorldTransform     { m4::Identity() };

    //                can this be a tag or smthn
    String            mName               {};
  };



} // namespace Tac

