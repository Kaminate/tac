#pragma once

#include "tac-std-lib/tac_ints.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h"

namespace Tac::Render
{
  enum class HandleType
  {
    kUnknown = 0,
    kSwapChain,
    kPipeline,
    kProgram,
    kBuffer,
    kTexture,
    kSampler,
    kCount,
  };

  struct IHandle
  {
    //using IdxType = u16;
    //using GenType = u16;
    //enum Idx : IdxType {};
    //enum Gen : GenType {}; // Generation
    enum Idx : u16 {};
    enum Gen : u16 {}; // Generation
    Idx mIdx {};
    Gen mGen {};
    bool operator == ( const IHandle& ) const = default;

    auto GetIndex() const { return mIdx; }
    auto GetGen() const { return mGen; }
  };


  auto HandleTypeToString( HandleType ) -> const char*;
  bool IsValid( IHandle::Idx, IHandle::Gen, HandleType ); // Defined in tac_render_backend.cpp


#define TAC_DEFINE_HANDLE( Name, Type ) struct Name : public IHandle             \
  {                                                                              \
    Name() = default;                                                            \
    explicit Name( IHandle h ) : IHandle{ h }                                 {} \
    explicit Name( IHandle::Idx idx, IHandle::Gen gen ) : IHandle{ idx, gen } {} \
    bool IsValid() const { return Tac::Render::IsValid( mIdx, mGen, Type ); }    \
    bool operator == ( const Name& ) const = default;                            \
  }

  struct SwapChainHandle; TAC_DEFINE_HANDLE( SwapChainHandle, Tac::Render::HandleType::kSwapChain );
  struct PipelineHandle; TAC_DEFINE_HANDLE( PipelineHandle, Tac::Render::HandleType::kPipeline );
  struct ProgramHandle; TAC_DEFINE_HANDLE( ProgramHandle, Tac::Render::HandleType::kProgram );
  struct BufferHandle; TAC_DEFINE_HANDLE( BufferHandle, Tac::Render::HandleType::kBuffer );
  struct TextureHandle; TAC_DEFINE_HANDLE( TextureHandle, Tac::Render::HandleType::kTexture );
  struct SamplerHandle; TAC_DEFINE_HANDLE( SamplerHandle, Tac::Render::HandleType::kSampler );


#undef TAC_DEFINE_HANDLE

  // Basically a variant that can hold any type of gpu resource
  struct ResourceHandle : public IHandle
  {
    ResourceHandle() = default;
    ResourceHandle( HandleType, IHandle );
    ResourceHandle( SwapChainHandle ); 
    ResourceHandle( PipelineHandle );
    ResourceHandle( ProgramHandle );
    ResourceHandle( BufferHandle );
    ResourceHandle( TextureHandle );
    ResourceHandle( SamplerHandle );
    operator SwapChainHandle() const;
    operator PipelineHandle() const;
    operator ProgramHandle() const;
    operator BufferHandle() const;
    operator TextureHandle() const;
    operator SamplerHandle() const;
    auto GetHandleType() const -> HandleType { return mHandleType; }
    bool IsValid() const;
    bool operator == ( const ResourceHandle& ) const = default;
    HandleType mHandleType {};
  };

} // namespace Tac::Render

