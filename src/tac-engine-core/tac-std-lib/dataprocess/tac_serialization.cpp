#include "tac-std-lib/dataprocess/tac_serialization.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h" // assert
#include "tac-std-lib/tac_ints.h"
#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/algorithm/tac_algorithm.h"

auto Tac::GetEndianness() -> Tac::Endianness
  {
    union U16B
    {
      u16 mu16;
      u8 mu8[ 2 ];
    };

    U16B u16b{};
    u16b.mu16 = 0xABCD;

    return ( u16b.mu8[ 0 ] == 0xCD && u16b.mu8[ 1 ] == 0xAB )
      ? Endianness::Little
      : Endianness::Big;
  }

namespace Tac
{
  // -----------------------------------------------------------------------------------------------

  void NetVarRegistration::Add( const char* name )
  {
    TAC_ASSERT( mMetaType );
    const int n{ mMetaType->GetMemberCount() };
    TAC_ASSERT( n <= 8 );
    for( int i{}; i < n; ++i )
    {
      const MetaMember& metaMember{ mMetaType->GetMember( i ) };
      if( metaMember.mName == ( StringView )name )
      {
        mNetMembers.Set( i );
        return;
      }
    }

    TAC_ASSERT_INVALID_CODE_PATH;
  }

  void NetVarRegistration::Read( ReadStream* stream, dynmc void* basePtr, Errors& errors ) const
  {
    TAC_ASSERT( mMetaType );
    TAC_ASSERT( stream );
    TAC_ASSERT( basePtr );

    TAC_DECL( const NetVarDiff diff{ stream->Read< NetVarDiff >( errors ) } );

    const int n{ mMetaType->GetMemberCount() };
    for( int i{}; i < n; ++i )
    {
      if( mNetMembers.IsSet( i ) && diff.IsSet(i) )
      {
        const MetaMember& metaMember{ mMetaType->GetMember( i ) };
        metaMember.mMetaType->Read( stream, metaMember.Get( basePtr ) );
      }
    }
  }

  void NetVarRegistration::Write( WriteStream* stream, const void* basePtr, NetVarDiff diff ) const
  {
    TAC_ASSERT( mMetaType );
    TAC_ASSERT( stream );
    TAC_ASSERT( basePtr );

    stream->Write( diff.mBitfield );

    const int n{ mMetaType->GetMemberCount() };
    for( int i{}; i < n; ++i )
    {
      if( mNetMembers.IsSet( i ) && diff.IsSet( i ) )
      {
        const MetaMember& metaMember{ mMetaType->GetMember( i ) };
        metaMember.mMetaType->Write( stream, metaMember.Get( basePtr ) );
      }
    }
  }

  auto NetVarRegistration::Diff( DiffParams diffParams ) const -> NetVarDiff
  {
    NetVarDiff result;

    const void* oldObj{ diffParams.mOld };
    const void* newObj{ diffParams.mNew };

    TAC_ASSERT( newObj );
    if( !oldObj )
    {
      result.SetAll();
      return result;
    }

    const int n{ mMetaType->GetMemberCount() };
    for( int i{}; i < n; ++i )
    {
      if( mNetMembers.IsSet( i ) )
      {
        const MetaMember& metaMember{ mMetaType->GetMember( i ) };
        const void* oldMember{ metaMember.Get( oldObj ) };
        const void* newMember{ metaMember.Get( newObj ) };
        const bool isEqual{ metaMember.mMetaType->Equals( oldMember, newMember ) };
        if( !isEqual )
          result.Set( i );
      }
    }

    return result;
  }

  // -----------------------------------------------------------------------------------------------

  void WriteStream::WriteBytes( const void* src, int n )
  {
    if( n )
    {
      dynmc void* dst{ Advance( n ) };
      MemCpy( dst, src, n );
    }
  }

  auto WriteStream::Advance( int n ) -> void*
  {
    const int oldSize{ mBytes.size() };
    const int newSize{ oldSize + n };
    mBytes.resize( newSize );
    return mBytes.data() + oldSize;
  }

  // -----------------------------------------------------------------------------------------------

  auto ReadStream::Advance( int n ) -> const void*
  {
    if( mIndex + n > mBytes.size() )
      return nullptr;

    const void* result { mBytes.data() + mIndex };
    mIndex += n;
    return result;
  }

  auto ReadStream::Remaining() const -> int { return mBytes.size() - mIndex; }

  void ReadStream::ReadBytes( void* dst, int n, Errors& errors )
  {
    if( n )
    {
      const void* src{ Advance( n ) };
      TAC_RAISE_ERROR_IF( !src, "Read past end of stream" );
      MemCpy( dst, src, n );
    }
  }

  // -----------------------------------------------------------------------------------------------

  // -----------------------------------------------------------------------------------------------

  NetEndianConverter::NetEndianConverter( Params params )
  {
    TAC_ASSERT( params.mFrom != Endianness::Unknown );
    TAC_ASSERT( params.mTo != Endianness::Unknown );
    mFlip = params.mFrom != params.mTo;
  }

  void NetEndianConverter::Convert( void* v, int n )
  {
    if( mFlip )
      Reverse( ( char* )v, ( char* )v + n );
  }
  auto NetEndianConverter::Convert( u8 v ) -> u8       { Convert( &v, sizeof( u8 ) ); return v; }
  auto NetEndianConverter::Convert( u16 v ) -> u16     { Convert( &v, sizeof( u16 ) ); return v; }
  auto NetEndianConverter::Convert( u32 v ) -> u32     { Convert( &v, sizeof( u32 ) ); return v; }
  auto NetEndianConverter::Convert( u64 v ) -> u64     { Convert( &v, sizeof( u64 ) ); return v; }
  auto NetEndianConverter::Convert( float v ) -> float { Convert( &v, sizeof( float ) ); return v; }

  // -----------------------------------------------------------------------------------------------


} // namespace Tac

