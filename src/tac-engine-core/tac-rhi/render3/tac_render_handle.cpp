#include "tac_render_handle.h" //self-inc

#include "tac-std-lib/error/tac_assert.h"

auto Tac::Render::HandleTypeToString( HandleType t ) -> const char*
{
  switch(t)
  {
  case HandleType::kBuffer:    return "Buffer";
  case HandleType::kSwapChain: return "SwapChain";
  case HandleType::kPipeline:  return "Pipeline";
  case HandleType::kProgram:   return "Program";
  case HandleType::kTexture:   return "Texture";
  case HandleType::kSampler:   return "Sampler";
  default: TAC_ASSERT_INVALID_CASE( t ); return "?";
  }
}

namespace Tac::Render
{
  ResourceHandle::ResourceHandle( HandleType t, IHandle h ) : IHandle( h ), mHandleType{ t } {}
  ResourceHandle::ResourceHandle( SwapChainHandle h ) : ResourceHandle( HandleType::kSwapChain, h ) {}
  ResourceHandle::ResourceHandle( PipelineHandle h )  : ResourceHandle( HandleType::kPipeline,  h ) {}
  ResourceHandle::ResourceHandle( ProgramHandle h )   : ResourceHandle( HandleType::kProgram, h ) {}
  ResourceHandle::ResourceHandle( BufferHandle h )    : ResourceHandle( HandleType::kBuffer, h ) {}
  ResourceHandle::ResourceHandle( TextureHandle h )   : ResourceHandle( HandleType::kTexture, h ) {}
  ResourceHandle::ResourceHandle( SamplerHandle h )   : ResourceHandle( HandleType::kSampler, h ) {}
  ResourceHandle::operator SwapChainHandle() const { TAC_ASSERT( mHandleType == HandleType::kSwapChain ); return SwapChainHandle( GetIndex(), GetGen() ); }
  ResourceHandle::operator PipelineHandle() const  { TAC_ASSERT( mHandleType == HandleType::kPipeline );  return PipelineHandle( GetIndex(), GetGen() ); }
  ResourceHandle::operator ProgramHandle() const   { TAC_ASSERT( mHandleType == HandleType::kProgram );   return ProgramHandle( GetIndex(), GetGen() ); }
  ResourceHandle::operator BufferHandle() const    { TAC_ASSERT( mHandleType == HandleType::kBuffer );    return BufferHandle( GetIndex(), GetGen() ); }
  ResourceHandle::operator TextureHandle() const   { TAC_ASSERT( mHandleType == HandleType::kTexture );   return TextureHandle( GetIndex(), GetGen() ); }
  ResourceHandle::operator SamplerHandle() const   { TAC_ASSERT( mHandleType == HandleType::kSampler );   return SamplerHandle( GetIndex(), GetGen() ); }
  bool ResourceHandle::IsValid() const
  {
    return Tac::Render::IsValid( mIdx, mGen, mHandleType );
  }

 // -----------------------------------------------------------------------------------------------

} // namespace Tac::Render
