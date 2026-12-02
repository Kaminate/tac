#pragma once

#include "tac-std-lib/preprocess/tac_preprocessor.h"
#include "tac-std-lib/containers/tac_vector.h"
#include "tac-std-lib/containers/tac_list.h"
#include "tac-std-lib/containers/tac_map.h"
#include "tac-engine-core/profile/tac_profile_function.h"

#if TAC_SHOULD_IMPORT_STD()
import std; // <thread>
#else
#include <thread>
#endif

namespace Tac
{
  struct ThreadProfileHistory
  {
    explicit ThreadProfileHistory( std::thread::id );
    ThreadProfileHistory( ThreadProfileHistory&& ) noexcept;
    ThreadProfileHistory( const ThreadProfileHistory& ) = delete;
    ~ThreadProfileHistory();
    void operator = ( ThreadProfileHistory&& ) noexcept;
    void operator = ( const ThreadProfileHistory& ) = delete;
    void Clear();
    void DeepCopy( const ThreadProfileHistory& );
    void RemoveOldFunctions();
    bool empty() const;

    // There are no 'frames', these are top-level functions added by
    // TAC_PROFILE_BLOCK/TAC_PROFILE_BLOCK_NAMED. By "top-level", we just mean that these
    // functions have no parent function
    //
    // So this list may contain the last kProfileStoreSeconds worth of top level functions.
    // If the entire frame is underneath a single TAC_PROFILE_BLOCK, then the size of this list
    // is the number of currently stored frames, although this doesn't necessarily have to be
    // the case.
    List< ProfileFunction* > mFunctions;
    std::thread::id          mThreadId;
  };

  struct ProfileHistory
  {
    ProfileHistory() = default;
    ProfileHistory( ProfileHistory&& ) noexcept = default;
    ProfileHistory( const ProfileHistory& ) = delete;
    auto operator = ( ProfileHistory&& ) noexcept -> ProfileHistory& = default;
    auto operator = ( const ProfileHistory& ) -> ProfileHistory& = delete;
    void Clear();
    void DeepCopy( const ProfileHistory& );
    bool empty() const;
    auto Find( std::thread::id ) -> ThreadProfileHistory*;
    Vector< ThreadProfileHistory > mThreadHistories;
  };


  auto ProfileRealTimeGetLastGameFrameBegin() -> RealTime;
  auto ProfileCopyHistory() -> ProfileHistory;
}

