#include "tac_dx12_program_mgr.h" // self-inc

#include "tac-dx/dx12/tac_renderer_dx12_ver3.h"
#include "tac-dx/dxc/tac_dxc.h"
#include "tac-dx/hlsl/tac_hlsl_preprocess.h"
#include "tac-engine-core/os/tac_os.h"
#include "tac-engine-core/shell/tac_shell_time.h"
#include "tac-rhi/render3/tac_render_backend.h"
#include "tac-std-lib/filesystem/tac_filesystem.h"
#include "tac-std-lib/dataprocess/tac_log.h"

namespace Tac::Render
{
  static const D3D_SHADER_MODEL sShaderModel   { D3D_SHADER_MODEL_6_6 };
  static GameTime               sHotReloadTick {};

  static auto GetHighestShaderModel( ID3D12Device* device ) -> D3D_SHADER_MODEL
  {
    const D3D_SHADER_MODEL lowestDefined { D3D_SHADER_MODEL_5_1 };
    const D3D_SHADER_MODEL highestDefined { D3D_SHADER_MODEL_6_7 }; // D3D_HIGHEST_SHADER_MODEL undefined?;
    for( D3D_SHADER_MODEL shaderModel { highestDefined };
         shaderModel >= lowestDefined;
         shaderModel = D3D_SHADER_MODEL( shaderModel - 1 ) )
    {
      dynmc D3D12_FEATURE_DATA_SHADER_MODEL featureData{ shaderModel };
      if( SUCCEEDED( device->CheckFeatureSupport(
        D3D12_FEATURE_SHADER_MODEL,
        &featureData,
        sizeof( D3D12_FEATURE_DATA_SHADER_MODEL ) ) ) )
      {
        // https://learn.microsoft.com/en-us/windows/win32/api/d3d12/ns-d3d12-d3d12_feature_data_shader_model
        //   After the function completes successfully, the HighestShaderModel field contains the
        //   highest shader model that is both supported by the device and no higher than the
        //   shader model passed in.
        // ^
        // |
        // +-- For some godforsaken fucking reason, this isn't the same as shaderModel
        return featureData.HighestShaderModel;
      }
    }

    return lowestDefined;
  }

  static auto PreprocessInputs( const ProgramParams& programParams, Errors& errors ) -> String
  {
#if 0
    if( programParams.mInputs.size() > 1 )
    {
      String combinedInputs;
      for( const String& input : programParams.mInputs )
      {
        TAC_DECL_RET( const String inputStr{
          LoadFilePath( sShaderDir + input + sShaderExt, errors ) } );

        combinedInputs += inputStr;
        combinedInputs += "\n";
      }

      TAC_CALL_RET( SaveToFile( filePath, combinedInputs, errors ) );
    }
#endif

    struct PreprocessorInput : public AssetPathStrings
    {
      PreprocessorInput( const ProgramParams& programParams )
      {
        const IDevice* device{ Render::RenderApi::GetRenderDevice() };
        const ProgramAttribs programAttribs{ device->GetInfo().mProgramAttribs };
        Vector< AssetPathString > assetPaths;
        for( const String& input : programParams.mInputs )
        {
          const AssetPathString inputAsset{ programAttribs.mDir + input + programAttribs.mExt };
          push_back( inputAsset );
        }
      }
    };
    return HLSLPreprocessor::ProcessFiles( PreprocessorInput( programParams ), errors );
  }

  static auto CompileProgram( StringView name,
                              const UTF8Path& outputDir,
                              StringView preprocessedShader,
                              Errors& errors ) -> DX12Program
  {
    TAC_DECL_RET( const DXCCompileOutput output{ DXCCompile(
      DXCCompileParams
      {
        .mName               { name },
        .mOutputDir          { outputDir },
        .mPreprocessedShader { preprocessedShader },
        .mShaderModel        { sShaderModel },
      }, errors ) } );
    const D3D12ProgramBindDescs programBindDescs( output.mReflInfo.mReflBindings );
    const DX12Program::Inputs programInputs( output.mReflInfo.mInputs );
    return DX12Program
    {
      .mVSBlob           { output.mVSBlob },
      .mPSBlob           { output.mPSBlob },
      .mCSBlob           { output.mCSBlob },
      .mVSBytecode       { output.GetVSBytecode() },
      .mPSBytecode       { output.GetPSBytecode() },
      .mCSBytecode       { output.GetCSBytecode() },
      .mProgramBindDescs { programBindDescs },
      .mInputs           { programInputs },
    };
  }

  // -----------------------------------------------------------------------------------------------

  void DX12ProgramMgr::Init( Errors& errors )
  {
    mDevice = DX12Renderer::sRenderer.mDevice;
    TAC_ASSERT( mDevice );

    mPipelineMgr = &DX12Renderer::sRenderer.mPipelineMgr;
    TAC_ASSERT( mPipelineMgr );

    const D3D_SHADER_MODEL highestShaderModel{ GetHighestShaderModel( mDevice ) };
    TAC_RAISE_ERROR_IF( sShaderModel > highestShaderModel, "Shader model too high" );
  }

  auto DX12ProgramMgr::FindProgram( ProgramHandle h ) -> DX12Program*
  {
    return h.IsValid() ? &mPrograms[ h.GetIndex() ] : nullptr;
  }

  void DX12ProgramMgr::DestroyProgram( ProgramHandle h )
  {
    if( h.IsValid() )
    {
      FreeHandle( h );
      mPrograms[ h.GetIndex() ] = {};
    }
  }

  auto DX12ProgramMgr::CreateProgramAtIndex( ProgramParams params, Errors& errors ) -> DX12Program
  {
    if( params.mName.empty() && params.mInputs.size() == 1 )
      params.mName = params.mInputs[ 0 ];

    TAC_RAISE_ERROR_IF_RETURN( params.mInputs.empty(), "Missing shader sources" );
    TAC_RAISE_ERROR_IF_RETURN( params.mName.empty(), "Missing shader name" );
    TAC_DECL_RET( const String preprocessedShader{ PreprocessInputs( params, errors ) } );
    const IDevice* device{ Render::RenderApi::GetRenderDevice() };
    const ProgramAttribs programAttribs{ device->GetInfo().mProgramAttribs };
    const String fileName{ params.mName + programAttribs.mExt };
    const UTF8Path outputDir{ RenderApi::GetShaderOutputPath() };
    TAC_DECL_RET( dynmc DX12Program program{
      CompileProgram( fileName, outputDir, preprocessedShader, errors ) } );
    TAC_DECL_RET( const DX12Program::HotReloadInputs hotReloadInputs( params, errors ) );
    program.mProgramParams = params;
    program.mHotReloadInputs = hotReloadInputs;
    return program;
  }

  auto DX12ProgramMgr::CreateProgram( ProgramParams params, Errors& errors ) -> ProgramHandle
  {
    TAC_DECL_RET( const DX12Program program{ CreateProgramAtIndex( params, errors ) } );
    const ProgramHandle h{ AllocProgramHandle() };
    mPrograms[ h.GetIndex() ] = program;
    return h;
  }

  auto DX12ProgramMgr::CreateProgramFromInlineHlsl( StringView hlsl, Errors& errors ) -> ProgramHandle
  {
    TAC_DECL_RET( const String preprocessedShader{
      HLSLPreprocessor::ProcessInlineHlsl( hlsl, errors ) } );
    TAC_DECL_RET( const DX12Program program{
      CompileProgram( "<inline hlsl>", {}, preprocessedShader, errors ) } );
    const ProgramHandle h{ AllocProgramHandle() };
    mPrograms[ h.GetIndex() ] = program;
    return h;
  }

  auto DX12ProgramMgr::GetProgramBindings_TEST( ProgramHandle h ) -> String
  {
    const DX12Program* program{ FindProgram( h ) };
    if( !program )
      return {};

    String result;
    for( const D3D12ProgramBindDesc& binding : program->mProgramBindDescs )
    {
      result += binding.mName;
      result += " ";
    }

    return result;
  }

  void DX12ProgramMgr::HotReload( Errors& errors )
  {
    const GameTime curTime{ GameTimer::GetElapsedTime() };
    const GameTimeDelta diffTime{ curTime - sHotReloadTick };
    if( diffTime.mSeconds < 1.0f )
      return;

    Vector< ProgramHandle > reloadedPrograms;
    const int n{ mPrograms.size()};
    for( int i{}; i < n; ++i )
    {
      const ProgramHandle h{ GetHandleAtIndex( HandleType::kProgram, i ) };
      dynmc DX12Program& program{ mPrograms[ i ] };
      int updatedTimeCount{};
      for( dynmc DX12Program::HotReloadInput& hotReloadInput : program.mHotReloadInputs )
      {
        TAC_DECL( const FileTime fileTime{ hotReloadInput.mFilePath.GetFileLastModifiedTime( errors ) } );
        if( hotReloadInput.mFileTime != fileTime )
        {
          hotReloadInput.mFileTime = fileTime;
          ++updatedTimeCount;
        }
      }

      if( !updatedTimeCount )
        continue;

      Errors reloadErrors;
      for( ;; )
      {
        const DX12Program reloaded{ CreateProgramAtIndex( program.mProgramParams, reloadErrors ) };
        if( reloadErrors )
        {
          const String errorStr{ reloadErrors.ToString() };
          LogApi::LogMessagePrintLine( errorStr );

          // The user gets a chance to fix the shader, then it retries
          const bool userWasAlerted{ OS::OSTryAlertUser( errorStr ) };
          TAC_RAISE_ERROR_IF( !userWasAlerted, errorStr );
          reloadErrors = {};
        }
        else
        {
          program = reloaded;
          break;
        }
      }

      reloadedPrograms.push_back( h );
    }

    sHotReloadTick = curTime;
    const Span< ProgramHandle > reloadedProgramSpan( reloadedPrograms.data(), reloadedPrograms.size() );
    TAC_CALL( mPipelineMgr->HotReload( reloadedProgramSpan, errors ) );
  }

} // namespace Tac::Render

