// Wall-clock time, measured with a monotonic clock.
// For simulation time, see GameTime/GameTimer in tac-engine-core/shell/tac_shell_time.h

#pragma once

#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/tac_ints.h"

namespace Tac
{
  struct RealTime
  {
    using NanosecondDuration = i64;

    RealTime() = default;
    RealTime( NanosecondDuration );
    auto TimeSinceEpoch() const -> NanosecondDuration;
    static auto Now() -> RealTime;
    NanosecondDuration mTimeSinceEpoch {};
  };

  struct RealTimeDelta
  {
    operator float() const;
    auto Format() const -> String;
    float mSeconds{};
  };

  struct RealTimer
  {
    void Start();
    auto Tick() -> RealTimeDelta;
    bool IsRunning() const;
    auto GetLastTick() const -> RealTime;

  private:
    RealTime mLastTick {};
    bool     mStarted  {};
  };

  // ie: "1 hour 2 minutes 3 seconds 4 miliseconds"
  auto FormatDuration( double seconds ) -> String;

  auto operator - ( const RealTime&, const RealTime& ) -> RealTimeDelta;
  auto operator -= ( RealTime&, const RealTimeDelta& ) -> RealTime&;
  auto operator -= ( RealTimeDelta&, const RealTimeDelta& ) -> RealTimeDelta&;
  auto operator += ( RealTimeDelta&, const RealTimeDelta& ) -> RealTimeDelta&;

} // namespace Tac
