#include "tac_level_editor_numgrid_tool.h" // self-inc

#include "tac-ecs/terrain/tac_numgrid.h"
#include "tac-engine-core/assetmanagers/tac_texture_asset_manager.h"
#include "tac-engine-core/graphics/ui/imgui/tac_imgui.h"
#include "tac-engine-core/hid/tac_app_keyboard_api.h"
#include "tac-engine-core/window/tac_app_window_api.h"
#include "tac-level-editor/windows/game/tac_level_editor_game_window.h"
#include "tac-level-editor/picking/tac_level_editor_mouse_picking.h"
#include "tac-level-editor/selection/tac_level_editor_entity_selection.h"
#include "tac-level-editor/tac_level_editor.h"

namespace Tac
{
  static int    sBrushIndex     {}; // selected brush
  static Errors sNumGridErrors  {};
  static bool   sSelectingBrush {};
  static bool   sShowAll        { true };

  // The selected grid, or any grid if none are selected
  static auto FindNumGrid() -> NumGrid*
  {
    for( Entity* entity : SelectedEntities::Iterate() )
      if( NumGrid* numGrid{ entity->GetComponent< NumGrid >() } )
        return numGrid;

    for( Entity* entity : Creation::GetWorld()->mEntities )
      if( NumGrid* numGrid{ entity->GetComponent< NumGrid >() } )
        return numGrid;

    return nullptr;
  }

  [[nodiscard]] static auto BrushesUI( const NumGrid* numGrid, Errors& errors ) -> int
  {
    for( int r{}; r < 8; ++r )
    {
      for( int c{}; c < 8; ++c )
      {
        const int i{ c + 8 * r };
        if( i >= numGrid->mImages.size() )
          break;
        AssetPathStringView imgPath{ numGrid->mImages[ i ] };
        Render::TextureHandle imgHandle{ imgPath.empty()
          ? Render::TextureHandle{}
          : TextureAssetManager::GetTexture( imgPath, errors ) };
        const v2 cursorPos{ ImGuiGetCursorPos() };
        const v2 buttonSize{ 50, 50 };
        if( ImGuiImageButton( imgHandle, buttonSize ) )
          return i;
        if( i == sBrushIndex) // highlight selected brush
          ImGuiGetDrawData()->AddBoxOutline(
            UI2DDrawData::Box{
              .mMini{ cursorPos - v2(1,1)},
              .mMaxi{ cursorPos + buttonSize + v2(1,1)} } );
        if( c != 7 )
          ImGuiSameLine();
      }
    }
    return -1;
  }

  NumGridTool NumGridTool::sInstance;

  NumGridTool::NumGridTool()
  {
    mDisplayName = "NumGrid";
    mIcon = "assets/editor/tools/numgrid_tool.png";
  }

  void NumGridTool::OnToolSelected()
  {
  }

  void NumGridTool::ToolUI()
  {
    if( const NumGrid* numGrid{ FindNumGrid() } )
    {
      ImGuiTextFmt( "Brush: %i", sBrushIndex );

      AssetPathStringView brushImgPath{ sBrushIndex < numGrid->mImages.size()
        ? ( AssetPathStringView )numGrid->mImages[ sBrushIndex ]
        : AssetPathStringView( "" ) };
      Render::TextureHandle brushImgHandle{ brushImgPath.empty()
        ? Render::TextureHandle{}
        : TextureAssetManager::GetTexture( brushImgPath, sNumGridErrors ) };
      ImGuiImage( brushImgHandle, v2( 50, 50 ) );

      ImGuiCheckbox( "Show All", &sShowAll );
      if( sShowAll )
      {
        if( int brushUI{ BrushesUI( numGrid, sNumGridErrors ) }; brushUI != -1 )
          sBrushIndex = ( u8 )brushUI;
      }
      else
      {
        ImGuiCheckbox( "Select Brush", &sSelectingBrush );
        ImGuiSetNextWindowPosition( AppKeyboardApi::GetMousePosScreenspace() );
        if( ImGuiBegin( "Select Brush", &sSelectingBrush, ImGuiWindowFlags_AutoResize ) )
        {
          if( int brushUI{ BrushesUI( numGrid, sNumGridErrors ) }; brushUI != -1 )
          {
            sSelectingBrush = false;
            sBrushIndex = ( u8 )brushUI;
          }

          ImGuiEnd();
        }
      }
    }
    else
    {
      ImGuiText( "No NumGrid in the world!" );
    }

    if( sNumGridErrors )
      ImGuiText( sNumGridErrors.ToString() );
  }

  void NumGridTool::Update()
  {
    if( !AppWindowApi::IsHovered( CreationGameWindow::GetWindowHandle() ) )
      return;
    if( !AppKeyboardApi::IsPressed( Key::MouseLeft ) )
      return;

    NumGrid* numGrid{ FindNumGrid() };
    if( !numGrid )
      return;

    Ray ray_worldspace{ CreationMousePicking::GetUnitWorldspaceMouseRay() };
    NumGrid::WorldspaceCorners corners{ numGrid->GetWorldspaceCorners() };
    Triangle triBL{ corners.mBL, corners.mBR, corners.mTL };
    Triangle triTR{ corners.mTR, corners.mTL, corners.mBR };

    int r{ -1 };
    int c{ -1 };
    if( RayTriangle rayTriBL( ray_worldspace, triBL ); rayTriBL.mValid )
    {
      c = ( int )( rayTriBL.mU * numGrid->mWidth );
      r = ( int )( rayTriBL.mV * numGrid->mHeight );
    }
    if( RayTriangle rayTriTR( ray_worldspace, triTR ); rayTriTR.mValid )
    {
      c = ( int )( ( 1 - rayTriTR.mU ) * numGrid->mWidth );
      r = ( int )( ( 1 - rayTriTR.mV ) * numGrid->mHeight );
    }

    // The far edges are exactly mWidth and mHeight
    c = Min( c, numGrid->mWidth - 1 );
    r = Min( r, numGrid->mHeight - 1 );

    if( r != -1 && c != -1 )
      numGrid->mData[ c + r * numGrid->mWidth ] = (u8)sBrushIndex;
  }
} // namespace Tac

