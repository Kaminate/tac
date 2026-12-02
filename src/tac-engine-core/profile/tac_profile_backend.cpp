#include "tac-engine-core/profile/tac_profile_backend.h"
#include "tac-engine-core/profile/tac_profile.h"
#include "tac-engine-core/profile/tac_profile_function_pool.h"
#include "tac-engine-core/shell/tac_shell_time.h"
#include "tac-std-lib/mutex/tac_mutex.h"
#include "tac-std-lib/algorithm/tac_algorithm.h"

namespace Tac
{
  struct ProfiledFunctions
  {
    struct Scope
    {
      ProfileHistory& mProfileHistory { sProfiledFunctions };
      LockGuard       mLockGuard      { sProfiledFunctionsMutex };
    };

  private:
    static ProfileHistory  sProfiledFunctions;
    static Mutex           sProfiledFunctionsMutex;
  };

  const float                   kProfileStoreSeconds{ 0.1f };

  // The function corresponding to the most recent unended ProfileBlockBegin() 
  // Following the parent chain forms the current call stack.
  thread_local ProfileFunction* sFunctionUnfinished{};

  static bool                   sIsRunning;
  static RealTime               sGameFrameRealTimeCurr;
  static RealTime               sGameFrameRealTimePrev;

  ProfileHistory                ProfiledFunctions::sProfiledFunctions;
  Mutex                         ProfiledFunctions::sProfiledFunctionsMutex;

  // -----------------------------------------------------------------------------------------------

  ThreadProfileHistory::ThreadProfileHistory( std::thread::id threadId ) : mThreadId( threadId ) {}

  ThreadProfileHistory::ThreadProfileHistory( ThreadProfileHistory&& other ) noexcept
  {
    Swap( mFunctions, other.mFunctions );
    Swap( mThreadId, other.mThreadId );
  }

  ThreadProfileHistory::~ThreadProfileHistory() { Clear(); }

  void ThreadProfileHistory::operator = ( ThreadProfileHistory&& other ) noexcept
  {
    Swap( mFunctions, other.mFunctions );
    Swap( mThreadId, other.mThreadId );
  }

  void ThreadProfileHistory::Clear()
  {
    for( ProfileFunction* fn : mFunctions )
      ProfileFunctionPool::sFunctionPool.Dealloc( fn );

    mFunctions.clear();
  }

  void ThreadProfileHistory::DeepCopy( const ThreadProfileHistory& other )
  {
    Clear();
    mThreadId = other.mThreadId;
    for( ProfileFunction* fn : other.mFunctions )
    {
      mFunctions.push_back( ProfileFunctionPool::sFunctionPool.AllocCopy( fn ) );
    }
  }

  bool ThreadProfileHistory::empty() const { return mFunctions.empty(); }

  void ThreadProfileHistory::RemoveOldFunctions()
  {
    const RealTime now { RealTime::Now() };
    for( auto it { mFunctions.begin() };
         it != mFunctions.end();
         it = mFunctions.erase( it ) )
    {
        ProfileFunction* profileFunction { *it };
        const float secondsAgo { now - profileFunction->mBeginTime };

        // Don't need to iterate the remaining functions, the list is chronological
        if( secondsAgo < kProfileStoreSeconds )
          return;

        ProfileFunctionPool::sFunctionPool.Dealloc( profileFunction );
    }
  }

  // -----------------------------------------------------------------------------------------------


  void ProfileHistory::Clear()
  {
    for( ThreadProfileHistory& threadHistory : mThreadHistories )
      threadHistory.Clear();

    mThreadHistories.clear();
  }

  void ProfileHistory::DeepCopy( const ProfileHistory& other )
  {
    Clear();
    for( const ThreadProfileHistory& otherThreadHistory : other.mThreadHistories )
      mThreadHistories.emplace_back( otherThreadHistory.mThreadId ).DeepCopy( otherThreadHistory );
  }

  bool ProfileHistory::empty() const
  {
    for( const ThreadProfileHistory& f : mThreadHistories )
      if( !f.empty() )
        return false;
    return true;
  }

  auto ProfileHistory::Find( std::thread::id id ) -> ThreadProfileHistory*
  {
    for(ThreadProfileHistory& perThreadData : mThreadHistories )
      if( perThreadData.mThreadId == id )
        return &perThreadData;
    return &mThreadHistories.emplace_back( id );
  }

  // -----------------------------------------------------------------------------------------------

  ProfileBlock::ProfileBlock( const char* name )
  {
    mName = name;
    mIsActive = sIsRunning;
    if( !mIsActive )
      return;
    
    ProfileFunction* function = ProfileFunctionPool::sFunctionPool.Alloc();
    function->mName = name;
    function->mBeginTime = RealTime::Now();

    if( sFunctionUnfinished )
      sFunctionUnfinished->AppendChild( function );
    sFunctionUnfinished = function;
  }

  ProfileBlock::~ProfileBlock()
  {
    if( !mIsActive )
      return;

    TAC_ASSERT( sFunctionUnfinished );

    // assume same string literal, dont strcmp. <-- hmm Tac::StringLiteral time?
    TAC_ASSERT( sFunctionUnfinished->mName == mName );

    sFunctionUnfinished->mEndTime = RealTime::Now();

    if( sFunctionUnfinished->mParent )
    {
      sFunctionUnfinished = sFunctionUnfinished->mParent;
      return;
    }

    // there should be one mutex per thread?
    ProfiledFunctions::Scope scope;
    ThreadProfileHistory* perThread { scope.mProfileHistory.Find( std::this_thread::get_id() ) };
    TAC_ASSERT(perThread);

    // Since we just added a top-level function, use this opportunity to clean old data.
    perThread->RemoveOldFunctions();
    perThread->mFunctions.push_back( sFunctionUnfinished );
    sFunctionUnfinished = nullptr;
  }

} // namespace Tac

auto Tac::ProfileCopyHistory() -> ProfileHistory
{
  if( !sIsRunning )
    return {};

  ProfiledFunctions::Scope scope;
  ProfileHistory historyCopy;
  historyCopy.DeepCopy( scope.mProfileHistory );
  return historyCopy;
}

void Tac::ProfileSetIsRuning( const bool isRunning ) { sIsRunning = isRunning; }

bool Tac::ProfileGetIsRuning() { return sIsRunning; }

void Tac::ProfileSetGameFrame()
{
  sGameFrameRealTimePrev = sGameFrameRealTimeCurr;
  sGameFrameRealTimeCurr = RealTime::Now();
}

auto Tac::ProfileRealTimeGetLastGameFrameBegin() -> RealTime { return sGameFrameRealTimePrev; }

