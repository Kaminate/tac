#pragma once


#include "tac-std-lib/error/tac_error_handling.h"
#include "tac-std-lib/math/tac_vector3.h"
#include "tac-std-lib/math/tac_matrix4.h"
#include "tac-std-lib/math/tac_math.h"

namespace Tac { struct Camera; }

namespace Tac
{
  struct GizmoMgr
  {
    void Update( Ray unitWorldspaceMouseRay, Errors& );
    bool IsTranslationWidgetActive( int ) const;
    void ComputeArrowLen( const Camera& );

    static auto WidgetRendererGetAxisWorld( const int iAxis ) -> m4;

    bool                mSelectedGizmo           {};
    v3                  mGizmoOrigin             {};
    bool                mTranslationGizmoVisible {};
    v3                  mTranslationGizmoDir     {};
    float               mTranslationGizmoOffset  {};
    int                 mTranslationGizmoAxis    {};
    bool                mGizmosEnabled           { true };
    float               mArrowLen                {};

    static GizmoMgr     sInstance;
  };

} // namespace Tac

