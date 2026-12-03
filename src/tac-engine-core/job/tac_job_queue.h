#pragma once

#include "tac-std-lib/error/tac_error_handling.h"

#if TAC_SHOULD_IMPORT_STD()
  import std;
#else
  #include <atomic>
#endif

namespace Tac
{
  struct Job
  {
    enum class State
    {
      JustBeenCreated,

      // Waiting for a worker thread to start the job
      ThreadQueued,

      // Set by the worker thread when it starts running
      ThreadRunning,

      // May be completed successfully, failed, or aborted
      ThreadFinished,

      Cleared,
    };

    virtual ~Job() = default;
    virtual void Execute( Errors& ) = 0;
    void Abort();
    auto GetState() const -> State;
    void SetState( State );
    bool IsJobCancelled() const;
    void Clear();

    static void JobQueueInit();
    static void JobQueueUninit();
    static void JobQueuePush( Job* );

    //                      Errors which occurred while running the job, passed to Execute()
    Errors                  mErrors          {};
    std::atomic< State > mState              { State::JustBeenCreated };
    std::atomic< bool >     mAbortRequested  { false };
  };

} // namespace Tac

