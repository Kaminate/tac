#pragma once

#include "tac-examples/tac_examples.h"
#include "tac-std-lib/error/tac_error_handling.h"
#include "tac-std-lib/containers/tac_vector.h"
#include "tac-rhi/render3/tac_render_handle.h"

namespace Tac
{

  struct ExampleFluid : public Example
  {
    struct Coord
    {
      int mRow;
      int mCol;
    };

    struct Grid
    {
      auto GetIndex( Coord ) const -> int;

      Vector< bool > mSolid{};
      int            mWidth{};
      int            mHeight{};
    };

    ExampleFluid();
    void Update( Errors& ) override;

    Render::BufferHandle   mSolidBuffer  {};
    Render::TextureHandle  mSolidTexture {};
    Render::ProgramHandle  mProgram      {};
    Render::PipelineHandle mPipeline     {};
    Grid                   mGrid         {};
  };
}
