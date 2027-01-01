// This file allows you to declare a metatype using this minimal header
#pragma once
namespace Tac { struct MetaType; }
#define TAC_META_DECL( T ) const Tac::MetaType& GetMetaType( const T& )

