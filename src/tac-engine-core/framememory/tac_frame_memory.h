#pragma once

namespace Tac
{
  struct StringView;


  void FrameMemoryInitThreadAllocator( int byteCount );
  auto FrameMemoryAllocate( int ) -> void*;
  auto FrameMemoryCopy( StringView ) -> StringView;
  auto FrameMemoryCopy( const void*, int n ) -> StringView;
  bool FrameMemoryIsAllocated( const void* );


} // namespace Tac

