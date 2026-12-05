#include "tac_log.h" // self-inc

#include "tac-std-lib/preprocess/tac_preprocessor.h"
#include "tac-std-lib/string/tac_string.h"
#include "tac-std-lib/string/tac_string_view.h"
#include "tac-std-lib/filesystem/tac_filesystem.h"
#include "tac-std-lib/containers/tac_fixed_vector.h"
#include "tac-std-lib/time/tac_real_time.h"

#if TAC_SHOULD_IMPORT_STD()
  import std;
#else
  #include <fstream>
  #include <filesystem>
  #include <iostream>
  #include <mutex>
#endif



namespace Tac
{


#if 0


  // TODO: fix log unhandled exceptions!!!!!!!!!!!!!!!!!!!
  // Q: How to repro?

  LogWindow::LogWindow()
  {
    int megabytes { 100 };
    int kilobytes { 1024 * megabytes };
    int bytes { 1024 * kilobytes };
    Resize( bytes );
  }
  LogWindow::~LogWindow()
  {
    Clear();
  }

  void LogWindow::Pop()
  {
    TAC_ASSERT( mStringCount );
    LogNumber stringByteCount { ReadStringLength( mBeginIndex ) };
    int freedByteCount { sizeof( LogNumber ) + stringByteCount };
    mBeginIndex = ( mBeginIndex + freedByteCount ) % mByteCount;
    mBytesUsed -= freedByteCount;
    mStringCount--;
  }

  void LogWindow::Push( const StringView& stringView )
  {
    const char* stringData { stringView.data() };
    if( mByteCount < ( int )sizeof( LogNumber ) )
      return;
    LogNumber stringLenMax { mByteCount - sizeof( LogNumber ) };
    auto stringLenOld { ( LogNumber )stringView.size() };
    LogNumber stringLen { Min( stringLenOld, stringLenMax ) };
    LogNumber requiredByteCount { stringLen + sizeof( LogNumber ) };
    for( ;; )
    {
      LogNumber remainingByteCount { mByteCount - mBytesUsed };
      if( remainingByteCount >= requiredByteCount )
        break;
      Pop();
    }
    Write( &stringLen, sizeof( LogNumber ) );
    Write( ( void* )stringData, stringLen );
    mStringCount++;
    mScrollToBottom = true;
  }

  auto LogWindow::VisualizeLog() -> String
  {
    int maxVisBytes { 1000 };
    if( mByteCount > maxVisBytes )
      return "Log too big to vis, max: " + ToString( maxVisBytes );
    char* bytes { mBytes };
    String result;
    for( int iByte {}; iByte < mByteCount; ++iByte )
    {
      char c { bytes[ iByte ] };
      if( !c )
        c = 'x';
      result += c;
    }
    return result;
  }

  void LogWindow::DebugImgui()
  {
    //if( !mIsVisible )
    //  return;
    //ImGui::SetNextWindowSize( ImVec2( 520, 600 ), ImGuiCond_FirstUseEver );
    //ImGui::Begin( "Log", &mIsVisible );
    //OnDestruct( ImGui::End() );
    //if( ImGui::CollapsingHeader( "Log Debug" ) )
    //{
    //  ImGui::Indent();
    //  OnDestruct( ImGui::Unindent() );
    //  if( ImGui::Button( "Clear" ) )
    //    Clear();
    //  ImGui::InputText( "Add text", mText );
    //  ImGui::SameLine();
    //  if( ImGui::Button( "Push: " ) )
    //    Push( mText );
    //  if( mStringCount && ImGui::Button( "Pop" ) )
    //    Pop();
    //  ImGui::InputInt( "New Size", &mNewSize );
    //  ImGui::SameLine();
    //  if( ImGui::Button( "Resize " ) )
    //    Resize( mNewSize );
    //  ImGui::Text( "Byte count: %i", mByteCount );
    //  ImGui::Text( "Bytes used: %i", mBytesUsed );
    //  ImGui::Text( "String count: %i", mStringCount );
    //  String percentStr = FormatPercentage( ( float )mBytesUsed, ( float )mByteCount );
    //  ImGui::Text( "Percent Used: %s", percentStr.c_str() );
    //  ImGui::Checkbox( "Is visible", &mIsVisible );
    //  if( ImGui::CollapsingHeader( "Debug Test" ) )
    //  {
    //    if( ImGui::Button( "Set DebugTest byte count" ) )
    //      Resize( 1000 );
    //    String debugtext = "ScriptGameClient: ScriptGameClient message: elapsed time is X minutes YY seconds ZZZ miliseconds";
    //    if( ImGui::Button( "Copy DebugTest text" ) )
    //      mText = debugtext;
    //    static bool mDebugTest;
    //    ImGui::Checkbox( "Auto Debug Test", &mDebugTest );
    //    if( mDebugTest )
    //      Push( debugtext );
    //  }
    //  ImGui::Text( '[' + VisualizeLog() + ']' );
    //}
    //if( ImGui::Button( "Clear Data" ) )
    //  ClearData();

    //ImGui::Separator();
    //ImGui::BeginChild( "scrolling", ImVec2( 0, 0 ), false, ImGuiWindowFlags_HorizontalScrollbar );
    //OnDestruct( ImGui::EndChild() );


    //LogNumber beginIndex = mBeginIndex;
    //for( int iLog = 0; iLog < mStringCount; ++iLog )
    //{
    //  LogNumber stringByteCount = ReadStringLength( beginIndex );
    //  beginIndex = ( beginIndex + sizeof( LogNumber ) ) % mByteCount;
    //  String s;
    //  s.resize( stringByteCount );
    //  Read( ( char* )s.data(), beginIndex, stringByteCount );
    //  ImGui::Text( s );
    //  beginIndex = ( beginIndex + stringByteCount ) % mByteCount;
    //}

    //if( mScrollToBottom )
    //{
    //  mScrollToBottom = false;
    //  ImGui::SetScrollHere( 1.0f );
    //}
  }

  auto LogWindow::ReadStringLength( int beginIndex ) -> LogNumber
  {
    LogNumber stringByteCount;
    Read( ( char* )&stringByteCount, beginIndex, sizeof( LogNumber ) );
    return stringByteCount;
  }

  void LogWindow::ClearData()
  {
    if( !mBytes )
      return;
    MemSet( mBytes, 0, mByteCount);
    mBytesUsed = 0;
    mStringCount = 0;
    mBeginIndex = 0;
  }

  void LogWindow::Clear()
  {
    ClearData();
    TAC_DELETE[] mBytes;
    mBytes = nullptr;
    mByteCount = 0;
  }

  void LogWindow::Resize( int byteCount )
  {
    Clear();
    mByteCount = byteCount;
    mBytes = TAC_NEW char[ byteCount ];
    ClearData();
  }

  void LogWindow::Write( void* src, int bytes )
  {
    char* dst { ( char* )mBytes + ( mBeginIndex + mBytesUsed ) % mByteCount };
    mBytesUsed += bytes;

    char* dstEnd { ( char* )dst + bytes };
    char* logEnd { mBytes + mByteCount };
    if( dstEnd > logEnd )
    {
      auto overshoot = ( LogNumber )( dstEnd - logEnd );
      auto writtenByteCount = ( LogNumber )( logEnd - ( char* )dst );
      MemCpy( dst, src, writtenByteCount );
      dst = mBytes;
      bytes = overshoot;
      src = ( char* )src + writtenByteCount;
    }
    MemCpy( dst, src, bytes );
  }

  void LogWindow::Read( char* dst, int beginIndex, int bytes )
  {
    char* srcBegin { mBytes + beginIndex };
    char* srcEnd { srcBegin + bytes };
    char* bufferEnd { mBytes + mByteCount };
    if( srcEnd > bufferEnd )
    {
      auto overshootBytes { ( LogNumber )( srcEnd - bufferEnd ) };
      bytes -= overshootBytes;
      MemCpy( dst, srcBegin, bytes );
      dst += bytes;
      bytes = overshootBytes;
      srcBegin = mBytes;
    }
    MemCpy( dst, srcBegin, bytes );
  }

#endif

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
    void Flush();
    void Update();
    void LogMessagePrint( StringView, LogApi::Severity );
    void LogMessagePrintLine( StringView, LogApi::Severity );
    void SetPath( UTF8Path );
    void Fatal( StringView );

  private:
    void OnAppend( LogApi::Severity );

    String           mBuffer       {};
    UTF8Path         mPath         { "default.tac.log" };
    std::ofstream    mOfs          {};
    bool             mTry          {};
    RealTime         mLastFlush    {};

    static constexpr int           kAutoFlushSize { 1024 * 1024 * 10 };
    static constexpr RealTimeDelta kFlushInterval { 1.0f };
  };

  // -----------------------------------------------------------------------------------------------

 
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
          sinceFlush < kFlushInterval )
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

  static Log sLog;

  // Guards sLog. Not recursive: asserts inside the locked region go through LogFatal, which doesn't
  // lock. The sinks aren't guarded, they're only added at startup and must be thread-safe
  static std::mutex sLogMutex;

  // -----------------------------------------------------------------------------------------------

  LogScope::~LogScope()
  {
    TAC_SCOPE_GUARD( std::lock_guard, sLogMutex );
    sLog.Flush();
  }

  // -----------------------------------------------------------------------------------------------

  void LogApi::LogAddSink(Sink sink)
  {
    sSinks.push_back( sink );
  }

  void LogApi::LogMessagePrint( const StringView sv, Severity severity )
  {
    SendToSinks( sv, severity );
    TAC_SCOPE_GUARD( std::lock_guard, sLogMutex );
    sLog.LogMessagePrint( sv, severity );
  }

  void LogApi::LogMessagePrintLine( const StringView sv, Severity severity )
  {
    SendToSinks( String( sv ) + '\n', severity );
    TAC_SCOPE_GUARD( std::lock_guard, sLogMutex );
    sLog.LogMessagePrintLine( sv, severity );
  }

  void LogApi::LogFlush()
  {
    TAC_SCOPE_GUARD( std::lock_guard, sLogMutex );
    sLog.Flush();
  }

  void LogApi::LogUpdate()
  {
    TAC_SCOPE_GUARD( std::lock_guard, sLogMutex );
    sLog.Update();
  }

  void LogApi::LogFatal( const StringView sv )
  {
    sLog.Fatal( sv ); // No lock
  }

  void LogApi::LogSetPath( const UTF8Path& path )
  {
    TAC_SCOPE_GUARD( std::lock_guard, sLogMutex );
    sLog.SetPath( path );
  }} // namespace Tac


