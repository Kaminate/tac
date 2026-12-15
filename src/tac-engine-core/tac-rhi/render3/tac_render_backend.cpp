#include "tac_render_backend.h" // self-inc

#include "tac-rhi/identifier/tac_id_collection.h"
#include "tac-std-lib/mutex/tac_mutex.h"
#include "tac-std-lib/error/tac_assert.h"

#include <limits>
#include <atomic>
#include <type_traits>

namespace Tac
{
  static constexpr Render::IHandle::Gen kMaxGen
  {
    std::numeric_limits< std::underlying_type_t< Render::IHandle::Gen >>::max()
  };

  static constexpr Render::IHandle::Idx kMaxIdx
  {
    std::numeric_limits< std::underlying_type_t< Render::IHandle::Idx >>::max()
  };
  
  struct IdMgr
  {
    auto Alloc() -> Render::IHandle;
    void Free( Render::IHandle );
    bool IsAlive( Render::IHandle ) const;
    bool IsAlive( Render::IHandle::Idx, Render::IHandle::Gen ) const;
    auto GetHandleAtIndex( int ) const -> Render::IHandle;

  private:

    static auto NextGen( Render::IHandle::Gen gen ) -> Render::IHandle::Gen
    {
      return gen == kMaxGen
        ? ( Render::IHandle::Gen )1
        : ( Render::IHandle::Gen )( gen + 1 );
    }

    using Generations = std::atomic< Render::IHandle::Gen >
      [
        kMaxIdx + 1
      ];

    IdCollection sCollection {};
    Mutex        sMtx        {};
    Generations  mGens       {};
  };

  auto IdMgr::Alloc() -> Render::IHandle
  {
    TAC_SCOPE_GUARD( LockGuard, sMtx );
    const int i{ sCollection.Alloc() };
    TAC_ASSERT_INDEX( i, TAC_ARRAY_SIZE( mGens ) );
    Render::IHandle::Gen gen{ mGens[ i ].load( std::memory_order_relaxed ) };
    if( !gen )
    {
      gen = ( Render::IHandle::Gen )1;
      mGens[ i ].store( gen, std::memory_order_relaxed );
    }
    return
    {
      .mIdx = ( Render::IHandle::Idx )i,
      .mGen = ( Render::IHandle::Gen )gen
    };
  }

  void IdMgr::Free( const Render::IHandle h )
  {
    if( !h.GetGen() )
      return;
    TAC_SCOPE_GUARD( LockGuard, sMtx );
    TAC_ASSERT_MSG( IsAlive( h ), "Freeing a handle that was already freed" );
    const int i{ h.GetIndex() };
    mGens[ i ].store( NextGen( h.GetGen() ), std::memory_order_relaxed );
    sCollection.Free( i );
  }

  auto IdMgr::GetHandleAtIndex( const int i ) const -> Render::IHandle
  {
    return Render::IHandle
    {
      ( Render::IHandle::Idx )i,
      ( Render::IHandle::Gen )mGens[ i ].load( std::memory_order_relaxed )
    };
  }

  bool IdMgr::IsAlive( const Render::IHandle h ) const
  {
    return IsAlive( h.GetIndex(), h.GetGen() );
  }

  bool IdMgr::IsAlive( Render::IHandle::Idx idx, Render::IHandle::Gen gen) const
  {
    return gen && mGens[ idx ].load( std::memory_order_relaxed ) == gen;
  }

  // -----------------------------------------------------------------------------------------------

  // 128KB each
  static IdMgr sIdMgrs[ ( int )Render::HandleType::kCount ];

  auto Render::AllocBufferHandle() -> BufferHandle       { return BufferHandle( sIdMgrs[ ( int )Render::HandleType::kBuffer ].Alloc() ); }
  auto Render::AllocPipelineHandle() -> PipelineHandle   { return PipelineHandle( sIdMgrs[ ( int )Render::HandleType::kPipeline ].Alloc() ); }
  auto Render::AllocProgramHandle() -> ProgramHandle     { return ProgramHandle( sIdMgrs[ ( int )Render::HandleType::kProgram ].Alloc() ); }
  auto Render::AllocSamplerHandle() -> SamplerHandle     { return SamplerHandle( sIdMgrs[ ( int )Render::HandleType::kSampler ].Alloc() ); }
  auto Render::AllocSwapChainHandle() -> SwapChainHandle { return SwapChainHandle( sIdMgrs[ ( int )Render::HandleType::kSwapChain ].Alloc() ); }
  auto Render::AllocTextureHandle() -> TextureHandle     { return TextureHandle( sIdMgrs[ ( int )Render::HandleType::kTexture ].Alloc() ); }
  void Render::FreeHandle( ResourceHandle h ) 
  {
    const HandleType type{ h.GetHandleType() };
    sIdMgrs[ ( int )type ].Free( h );
  }

  auto Render::GetHandleAtIndex( const HandleType type, const int i ) -> IHandle
  {
    return sIdMgrs[ ( int )type ].GetHandleAtIndex( i );
  }

  bool Render::IsValid( IHandle::Idx idx, IHandle::Gen gen, HandleType type )
  {
    return sIdMgrs[ ( int )type ].IsAlive( idx, gen );
  }

} // namespace Tac
