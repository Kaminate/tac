#include "tac_job_queue.h" // self-inc

#include "tac-std-lib/containers/tac_ring_vector.h"
#include "tac-std-lib/containers/tac_vector.h"
#include "tac-std-lib/math/tac_math.h"

#if TAC_SHOULD_IMPORT_STD()
  import std;
#else
  #include <thread>
  #include <mutex>
  #include <condition_variable>
#endif

namespace Tac
{
  static const int             kMinThreadCount        { 4 };
  static float                 sJobQueueMinJobSeconds {};

  struct JobQueueData
  {
    Vector< std::thread >   mThreads         {};
    std::mutex              mMutex           {};
    std::condition_variable mJobPushed       {};
    RingVector< Job* >      mUnstarted       {}; // The jobs are unowned
    std::atomic< bool >     mRunning         {};
  };

  // Never deallocated, so jobs can still reference during program exit
  static JobQueueData* sJobQueueData;

  // Returns nullptr once the queue stops
  static auto GetJob() -> Job*
  {
    std::unique_lock lock( sJobQueueData->mMutex );
    sJobQueueData->mJobPushed.wait( lock, []()
    {
      return !sJobQueueData->mRunning || !sJobQueueData->mUnstarted.empty();
    } );
    return sJobQueueData->mRunning ? sJobQueueData->mUnstarted.Pop() : nullptr;
  }

  static void WorkerThread()
  {
    const std::chrono::milliseconds minJobRunMsec( ( int )( sJobQueueMinJobSeconds * 1000 ) );

    // const std::thread::id id = std::this_thread::get_id();
    while( Job* job{ GetJob() } )
    {
      std::this_thread::sleep_for( minJobRunMsec );

      job->SetState( Job::State::ThreadRunning );
      job->Execute( job->mErrors );
      job->SetState( Job::State::ThreadFinished );
    }
  }

  void Job::Abort()
  {
    mAbortRequested = true;
  }

  bool Job::IsJobCancelled() const
  {
    return mAbortRequested || !sJobQueueData->mRunning;
  }

  void Job::SetState( State state )
  {
    mState = state;
  }

  void Job::Clear()
  {
    mErrors.clear();
    mState = State::Cleared;
    mAbortRequested = false;
  }

  auto Job::GetState() const -> State
  {
    return mState;
  }

  void Job::JobQueuePush( Job* job )
  {
    job->SetState( State::ThreadQueued );
    job->mErrors.clear();
    {
      TAC_SCOPE_GUARD( std::lock_guard, sJobQueueData->mMutex );
      sJobQueueData->mUnstarted.Push( job );
    }

    sJobQueueData->mJobPushed.notify_one();
  }

  void Job::JobQueueInit()
  {
    const int threadCount{ Max( ( int )std::thread::hardware_concurrency(), kMinThreadCount ) };

    sJobQueueData = TAC_NEW JobQueueData;
    sJobQueueData->mThreads.resize( threadCount );
    sJobQueueData->mRunning = true;
    for( int i{}; i < threadCount; ++i )
      sJobQueueData->mThreads[ i ] = std::thread( WorkerThread );
  }

  void Job::JobQueueUninit()
  {
    if( !sJobQueueData )
      return;

    {
      // Under the lock, otherwise a worker could check the flag, miss the notify, then wait forever
      TAC_SCOPE_GUARD( std::lock_guard, sJobQueueData->mMutex );
      sJobQueueData->mRunning = false;
    }

    sJobQueueData->mJobPushed.notify_all();

    for( std::thread& thread : sJobQueueData->mThreads )
      thread.join();
  }
} // namespace Tac


