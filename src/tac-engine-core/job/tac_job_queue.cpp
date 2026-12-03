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
  static bool                  sJobQueueRunning       {};

  struct JobQueueData
  {
    Vector< std::thread >   mThreads       {};
    std::mutex              mMutex         {};
    std::condition_variable mJobPushed     {};
    RingVector< Job* >      mUnstarted     {}; // The jobs are unowned
  };

  // Never deallocated, so jobs can still reference during program exit
  static JobQueueData* sJobQueueData;

  static auto GetJob() -> Job*
  {
    std::unique_lock lock( sJobQueueData->mMutex );
    sJobQueueData->mJobPushed.wait( lock, []() { return !sJobQueueData->mUnstarted.empty(); } );
    return sJobQueueData->mUnstarted.Pop();
  }

  static void WorkerThread()
  {
    const std::chrono::milliseconds minJobRunMsec( ( int )( sJobQueueMinJobSeconds * 1000 ) );

    // const std::thread::id id = std::this_thread::get_id();
    while( sJobQueueRunning )
    {
      Job* job{ GetJob() };

      std::this_thread::sleep_for( minJobRunMsec );

      job->SetState( JobState::ThreadRunning );
      job->Execute( job->mErrors );
      job->SetState( JobState::ThreadFinished );
    }
  }

  void Job::Abort()
  {
    mAbortRequested = true;
  }

  bool Job::AbortRequested() const
  {
    return mAbortRequested;
  }

  void Job::SetState( JobState JobState )
  {
    mAsyncLoadStatus = JobState;
  }

  void Job::Clear()
  {
    mErrors.clear();
    mAsyncLoadStatus = JobState::Cleared;
    mAbortRequested = false;
  }

  auto Job::GetStatus() const -> JobState
  {
    //mStatusMutex.lock();
    const JobState JobState{ mAsyncLoadStatus };
    //mStatusMutex.unlock();
    return JobState;
  }

  void Job::JobQueuePush( Job* job )
  {
    job->SetState( JobState::ThreadQueued );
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
    sJobQueueRunning = true;
    for( int i{}; i < threadCount; ++i )
    {
      std::thread& curThread{ sJobQueueData->mThreads[ i ] };
      curThread = std::thread( WorkerThread );
      curThread.detach();
    }
  }
} // namespace Tac


