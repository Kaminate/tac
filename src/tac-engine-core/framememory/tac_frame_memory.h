#pragma once

namespace Tac
{
  struct StringView;


  void FrameMemoryInitThreadAllocator( int byteCount );
  void FrameMemoryBeginFrame();
  auto FrameMemoryGetPeakByteCount() -> int;
  auto FrameMemoryGetCapacity() -> int;
  auto FrameMemoryAllocate( int byteCount, int alignment = 16 ) -> void*;
  auto FrameMemoryCopy( StringView ) -> StringView;
  auto FrameMemoryCopy( const void*, int n ) -> StringView;
  bool FrameMemoryIsAllocated( const void* );


} // namespace Tac

