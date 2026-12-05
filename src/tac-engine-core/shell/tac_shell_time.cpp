#include "tac-engine-core/shell/tac_shell_time.h"

#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/math/tac_math.h" // Min

namespace Tac
{
  static RealTimer     sRealTimer     {};
  static GameTime      sElapsedTime   {};
  static RealTimeDelta sAccumulator   {};
  static GameFrame     sElapsedFrames {};
  static bool          sRanFirstStep  {};

  // -----------------------------------------------------------------------------------------------

  auto GameTime::Format() const -> String                     { return FormatDuration( mSeconds ); } 
  GameTime::operator double() const                           { return mSeconds; }

  // -----------------------------------------------------------------------------------------------

  auto GameTimeDelta::Format() const -> String                { return FormatDuration( mSeconds ); } 
  GameTimeDelta::operator float() const                       { return mSeconds; }

  // -----------------------------------------------------------------------------------------------

  void GameTimer::Tick()
  {
    if( !sRealTimer.IsRunning() )
    {
      sRealTimer.Start();
      return;
    }

    const RealTimeDelta dt{ sRealTimer.Tick() };
    const float maxBacklog{ TAC_DT.mSeconds * 4.0f };
    sAccumulator.mSeconds = Min( sAccumulator.mSeconds + dt.mSeconds, maxBacklog );
  }

  bool GameTimer::TryStep()
  {
    // The first step runs immediately, so that GameFrame 0 has GameTime 0
    if( !sRanFirstStep )
    {
      sRanFirstStep = true;
      return true;
    }

    if( sAccumulator < TAC_DT )
      return false;

    sAccumulator -= RealTimeDelta{ .mSeconds { TAC_DT } };
    sElapsedTime += GameTimeDelta{ .mSeconds { TAC_DT } };
    sElapsedFrames++;
    return true;
  }
  auto GameTimer::GetElapsedTime() -> GameTime                { return sElapsedTime; }
  auto GameTimer::GetElapsedFrames() -> GameFrame             { return sElapsedFrames; }
  auto GameTimer::GetInterpolationT() -> float
  {
    const RealTimeDelta sinceTick{ RealTime::Now() - sRealTimer.GetLastTick() };
    const float t{ ( sAccumulator.mSeconds + sinceTick.mSeconds ) / TAC_DT.mSeconds };
    return Min( t, 1.0f );
  }

} // namespace Tac

auto Tac::operator += ( GameTime& stamp, const GameTimeDelta& diff ) -> GameTime&
{
  stamp.mSeconds += (double)diff.mSeconds;
  return stamp;
}

auto Tac::operator += ( GameTimeDelta& duration, const GameTimeDelta& other ) -> GameTimeDelta&
{
  duration.mSeconds += other.mSeconds;
  return duration;
}

auto Tac::operator -= ( GameTimeDelta& duration, const GameTimeDelta& other ) -> GameTimeDelta&
{
  duration.mSeconds -= other.mSeconds;
  return duration;
}

bool Tac::operator == ( const GameTime& a, const GameTime& b )
{
  return a.mSeconds == b.mSeconds;
}

bool Tac::operator < ( const GameTimeDelta& a, const GameTimeDelta& b)
{
  return a.mSeconds < b.mSeconds;
}

bool Tac::operator > ( const GameTimeDelta& a, const GameTimeDelta& b)
{
  return a.mSeconds > b.mSeconds;
}

auto Tac::operator - ( const GameTime& a, const GameTime& b ) -> GameTimeDelta
{
  return GameTimeDelta{ .mSeconds { float( a.mSeconds - b.mSeconds )} };
}

auto Tac::operator + ( const GameTimeDelta& a, const GameTime& b ) -> GameTime
{
  return GameTime{ .mSeconds { ( double )a.mSeconds + b.mSeconds } };
}

auto Tac::operator + ( const GameTime& a, const GameTimeDelta& b) -> GameTime
{
  return GameTime{ .mSeconds{ a.mSeconds + ( double )b.mSeconds } };
}
