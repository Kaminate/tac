#include "tac_log.h" // self-inc

#include "tac-std-lib/preprocess/tac_preprocessor.h"
#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/string/tac_string_view.h"
#include "tac-std-lib/filesystem/tac_filesystem.h"
#include "tac-std-lib/containers/tac_fixed_vector.h"
#include "tac-std-lib/memory/tac_memory.h"
#include "tac-std-lib/time/tac_real_time.h"

#include <fstream>
#include <filesystem>
#include <iostream>
#include <mutex>



namespace Tac
{

  // -----------------------------------------------------------------------------------------------


  static FixedVector< LogApi::Sink, 8 > sSinks;

  static void SendToSinks( const StringView sv, const LogApi::Severity severity )
  {
    for( LogApi::Sink sink : sSinks )
      sink( sv, severity );
  }

  // -----------------------------------------------------------------------------------------------

  struct Log
  {
    static auto Instance() -> Log&;

    void Flush();
    void Update();
    void LogMessagePrint( StringView, LogApi::Severity );
    void LogMessagePrintLine( StringView, LogApi::Severity );
    void SetPath( UTF8Path );
    void Fatal( StringView );

  private:
    void OnAppend( LogApi::Severity );

    friend struct LockedLog;

    std::mutex       mMutex        {};
    String           mBuffer       {};
    UTF8Path         mPath         { "default.tac.log" };
    std::ofstream    mOfs          {};
    bool             mTry          {};
    RealTime         mLastFlush    {};

    static constexpr int           kAutoFlushSize { 1024 * 1024 * 10 };
    static constexpr RealTimeDelta kFlushInterval { 1.0f };
  };

  struct LockedLog
  {
    LockedLog() : mLog{ Log::Instance() }, mLock{ mLog.mMutex } {}
    auto operator ->() -> Log* { return &mLog; }

  private:
    Log&                          mLog;
    std::lock_guard< std::mutex > mLock;
  };

  // -----------------------------------------------------------------------------------------------

  auto Log::Instance() -> Log&
  {
    static Log* sLog{ TAC_NEW Log }; // Intentionally never freed
    return *sLog;
  }

  void Log::SetPath( UTF8Path path )
  {
    if( path != mPath )
    {
      mOfs = {};
      mPath = path;
      mTry = false;
    }
  }

  void Log::Fatal( const StringView sv )
  {
    SendToSinks( sv, LogApi::kError );
    std::cerr << String( sv ).c_str();
    const std::ios_base::openmode mode{ std::ios::out | ( mOfs.is_open() ? std::ios::app : std::ios::trunc ) };
    const std::filesystem::path stdPath{ ( char8_t* )mPath.c_str() };
    if( std::ofstream ofs( stdPath, mode ); ofs.is_open() )
    {
      ofs.write( mBuffer.data(), mBuffer.size() );
      ofs.write( sv.data(), sv.size() ) << '\n';
    }
  }

  void Log::Flush()
  {
    if( !mTry )
    {
      const std::ios_base::openmode mode{ std::ios::out | std::ios::trunc };
      const std::filesystem::path stdPath{ ( char8_t* )mPath.c_str() };
      mOfs.open( stdPath, mode );
      if( !mOfs.is_open() )
      {
        String errMsg{ String() + "Log failed to open " + mPath.c_str() };
        SendToSinks( errMsg, LogApi::kError );
        std::cerr.write( errMsg.data(), errMsg.size() );
        mBuffer.clear();
      }
      mTry = true;
    }

    if( !mBuffer.empty() && mOfs.is_open() )
    {
      const char* data{ mBuffer.data() };
      const int n{ mBuffer.size() };
      mOfs.write( data, n );
      mOfs.flush();
      mBuffer.clear();
    }

    mLastFlush = RealTime::Now();
  }

  void Log::Update()
  {
    if( !mBuffer.empty() )
      if( const RealTimeDelta sinceFlush{ RealTime::Now() - mLastFlush };
          sinceFlush >= kFlushInterval )
        Flush();
  }

  void Log::LogMessagePrintLine( const StringView sv, const LogApi::Severity severity )
  {
    if( severity < LogApi::kInfo ) // kDebug goes to the sinks only
      return;

    if( mTry && !mOfs.is_open() )
      return;

    mBuffer += sv;
    mBuffer += '\n';
    OnAppend( severity );
  }

  void Log::LogMessagePrint( const StringView sv, const LogApi::Severity severity )
  {
    if( severity < LogApi::kInfo ) // kDebug goes to the sinks only
      return;

    if( mTry && !mOfs.is_open() )
      return;

    mBuffer += sv;
    OnAppend( severity );
  }

  void Log::OnAppend( const LogApi::Severity severity )
  {
    if( severity >= LogApi::kWarning || mBuffer.size() > kAutoFlushSize )
      Flush();
  }

  // -----------------------------------------------------------------------------------------------

  void LogApi::LogAddSink(Sink sink)
  {
    sSinks.push_back( sink );
  }

  void LogApi::LogMessagePrint( const StringView sv, Severity severity )
  {
    SendToSinks( sv, severity );
    LockedLog()->LogMessagePrint( sv, severity );
  }

  void LogApi::LogMessagePrintLine( const StringView sv, Severity severity )
  {
    SendToSinks( String( sv ) + '\n', severity );
    LockedLog()->LogMessagePrintLine( sv, severity );
  }

  void LogApi::LogFlush()
  {
    LockedLog()->Flush();
  }

  void LogApi::LogUpdate()
  {
    LockedLog()->Update();
  }

  void LogApi::LogFatal( const StringView sv )
  {
    Log::Instance().Fatal( sv ); // No lock
  }

  void LogApi::LogSetPath( const UTF8Path& path )
  {
    LockedLog()->SetPath( path );
  }

} // namespace Tac


