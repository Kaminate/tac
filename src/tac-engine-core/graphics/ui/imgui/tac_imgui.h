// This file is responsible for containing the client facing imgui api

#pragma once

#include "tac-std-lib/string/tac_codepoint.h"
#include "tac-engine-core/shell/tac_shell_time.h"
#include "tac-engine-core/window/tac_window_handle.h" // WindowHandle
#include "tac-engine-core/graphics/ui/tac_ui_2d.h" // UI2DDrawData
#include "tac-engine-core/settings/tac_settings_node.h"
#include "tac-std-lib/containers/tac_vector.h"
#include "tac-std-lib/math/tac_vector2i.h"
#include "tac-std-lib/math/tac_vector4.h"
#include "tac-std-lib/preprocess/tac_preprocessor.h"


namespace Tac
{
  struct ImGuiID
  {
    ImGuiID( HashValue value = 0 ) : mValue( value ) {}
    bool        IsValid() const { return mValue; }
    operator    HashValue() const { return mValue; }
    friend auto operator <=> ( const ImGuiID&, const ImGuiID& ) = default;

    HashValue mValue{};
  };

  // Lets ImGuiID be a key in Tac::Map and Tac::Set
  inline auto Hash( ImGuiID id ) -> HashValue { return id.mValue; }

  struct ImGuiDesktopWindow
  {
    virtual ~ImGuiDesktopWindow() = default;

    WindowHandle    mWindowHandle      {};
    float           mMonitorDpi        { 96 };
    Optional< v2i > mRequestedPosition {};
    Optional< v2i > mRequestedSize     {};
  };

  // +--> x
  // |
  // v
  // y
  struct ImGuiRect
  {
    static auto FromPosSize( v2 pos, v2 size ) -> ImGuiRect;
    static auto FromMinMax( v2 mini, v2 maxi ) -> ImGuiRect;
    auto GetWidth() const -> float;
    auto GetHeight() const -> float;
    auto GetSize() const -> v2;
    bool ContainsPoint( v2 ) const;
    bool Contains( const ImGuiRect& ) const;
    bool Overlaps( const ImGuiRect& ) const;
    v2 mMini  {};
    v2 mMaxi  {};
  };

  enum ImGuiWindowFlags
  {
    ImGuiWindowFlags_None = 0,
    ImGuiWindowFlags_NoTitleBar = 1 << 0,
    ImGuiWindowFlags_NoResize = 1 << 1,
    ImGuiWindowFlags_AutoResize = 1 << 2,
    ImGuiWindowFlags_NoBorder = 1 << 3,
  };
  inline auto operator | ( ImGuiWindowFlags a, ImGuiWindowFlags b ) -> ImGuiWindowFlags { return ( ImGuiWindowFlags )( ( u32 )a | ( u32 )b ); }

  enum class ImGuiCol
  {
    Text,
    TextSelection,
    WindowBackground,
    ChildWindowBackground,
    ResizeGrip,
    FrameBG,
    FrameBGHovered,
    FrameBGActive,
    Scrollbar,
    ScrollbarHovered,
    ScrollbarActive,
    ScrollbarBG,
    Checkmark,

    Count,
  };

  enum class ImGuiMouseCursor
  {
    kNone = 0,
    kArrow,
    kResizeNS,
    kResizeEW,
    kResizeNE_SW,
    kResizeNW_SE,
    kResizeNS_EW,
    kCount,
  };

  enum ImGuiNodeFlags
  {
    ImGuiNodeFlags_None        = 0,
    ImGuiNodeFlags_DefaultOpen = 1 << 0
  };

  enum class ImGuiCondition
  {
    kNone = 0,
    kAlways,
    kFirstUse
  };

  struct UIStyle
  {
    UIStyle();

    // outside of the padding is used for window resize
    float windowPadding                     { 8 };

    //    what is itemspaceing?
    v2    itemSpacing                       { 8, 4 };

    float fontSize                          { 23 };
    float buttonPadding                     { 3.0f };
    v4    colors[ ( int )ImGuiCol::Count ]  {};
  };

  struct BeginFrameData
  {
    GameTime     mElapsedSeconds;
    WindowHandle mMouseHoveredWindow;
  };

  struct ImGuiInitParams
  {
    int                mMaxGpuFrameCount {};
    SettingsNode       mSettingsNode     {};
  };

  auto ImGuiGetMouseCursor() -> ImGuiMouseCursor;
  auto ImGuiGetColName( ImGuiCol ) -> const char*;
  auto ImGuiGetFontSizePx() -> float;
  auto ImGuiGetItemSpacingPx() -> v2;
  auto ImGuiGetWindowPaddingPx() -> float;
  auto ImGuiGetButtonPaddingPx() -> float;

  //   ImGui System Functions
  void ImGuiInit( const ImGuiInitParams&, Errors& );
  void ImGuiUninit();
  void ImGuiSaveWindowSettings( WindowHandle );
  void ImGuiDebugDraw();

  //   ImGuiBegin functions
  bool ImGuiBegin( StringView, bool* open = {}, ImGuiWindowFlags = {} );
  bool ImGuiBeginMenuBar();
  bool ImGuiBeginMenu( StringView );
  bool ImGuiBeginChild( StringView, const v2& size );
  void ImGuiBeginGroup();
  void ImGuiBeginFrame( const BeginFrameData& );

  //   ImGuiEnd functions
  void ImGuiEnd();
  void ImGuiEndMenuBar();
  void ImGuiEndMenu();
  void ImGuiEndChild();
  void ImGuiEndGroup();
  void ImGuiEndFrame( Errors& );

  void ImGuiPushFontSize( float );
  void ImGuiPopFontSize();

  void ImGuiIndent();
  void ImGuiUnindent();

	auto ImGuiGetWindowHandle() -> WindowHandle;
	auto ImGuiGetWindowHandle( StringView ) -> WindowHandle;
  auto ImGuiGetWindowPos() -> v2;
  auto ImGuiGetWindowContentRegionMin() -> v2;
  auto ImGuiGetContentRect() -> ImGuiRect;
  auto ImGuiGetDrawData() -> UI2DDrawData*;
  void ImGuiSetIsScrollbarEnabled( bool );

  //   ImGuiSetNextWindow...
	void ImGuiSetNextWindowMoveResize();
	void ImGuiSetNextWindowPosition( v2, ImGuiCondition = ImGuiCondition::kNone );
	void ImGuiSetNextWindowStretch();
	void ImGuiSetNextWindowHandle( const WindowHandle& );
  void ImGuiSetNextWindowSize( v2, ImGuiCondition = ImGuiCondition::kNone );
  void ImGuiSetNextWindowDisableBG();

  // TODO: prefix with ImGui
  auto ImGuiGetID( StringView ) -> ImGuiID;
  void ImGuiPushID( StringView );
  void ImGuiPopID();

  //   ImGuiText

  void ImGuiText( StringView ); // draws the text as is
  void ImGuiTextFmt( const char* fmt, ... ); // printf-style
  //void ImGuiText( StringView );
  bool ImGuiInputText( StringView label, String& text );


  //   ImGuiButton
  bool ImGuiButton( StringView, v2 size = { 0, 0 } );
  bool ImGuiInvisibleButton( StringView, v2 size = { 0, 0 } );

  bool ImGuiSelectable( StringView , bool );
  bool ImGuiCheckbox( StringView , bool* );
  void ImGuiImage( Render::TextureHandle, const v2& size, const v4& color = { 1, 1, 1, 1 } );
  bool ImGuiImageButton( Render::TextureHandle, const v2& size, const v4& color = { 1, 1, 1, 1 } );
  bool ImGuiCollapsingHeader( StringView, ImGuiNodeFlags = ImGuiNodeFlags_None );
  void ImGuiSameLine();
  void ImGuiSeparator();

  //   ImGuiDragFloat
  bool ImGuiDragFloat( StringView, float* );
  bool ImGuiDragFloat2( StringView, float* );
  bool ImGuiDragFloat3( StringView, float* );
  bool ImGuiDragFloat4( StringView, float* );
       
  //   ImGuiDragInt
  bool ImGuiDragInt( StringView, int* );
  bool ImGuiDragInt2( StringView, int* );
  bool ImGuiDragInt3( StringView, int* );
  bool ImGuiDragInt4( StringView, int* );

  auto ImGuiGetCursorPos() -> v2;
  void ImGuiSetCursorPos( v2 local );

  auto ImGuiGetStyle() -> UIStyle&;
  auto ImGuiGetColor( ImGuiCol ) -> const v4&;

  void ImGuiSetColor( ImGuiCol, v4 );
  void ImGuiDefaultColors();
  void ImGuiDebugColors();

  
  void ImGuiPlatformRenderFrameBegin( Errors& );
  void ImGuiPlatformRender( Errors& );
  void ImGuiPlatformPresent( Errors& );
  void ImGuiPlatformHandleDpiChange( WindowHandle );

#define TAC_IMGUI_INDENT_BLOCK            ImGuiIndent();                          \
                                          TAC_ON_DESTRUCT( ImGuiUnindent() );

#define TAC_IMGUI_FONT_SIZE_BLOCK( size ) ImGuiPushFontSize( size );              \
                                          TAC_ON_DESTRUCT( ImGuiPopFontSize() );

#if 1 // todo: refactor
  struct TextInputData;
  void TextInputDataUpdateKeys( TextInputData* inputData,
                                const v2& mousePos,
                                const v2& textPos );

  //int GetCaret( const Vector< Codepoint >& codepoints,
  //              float mousePos );
  void TextInputDataDrawSelection( TextInputData* inputData,
                                   UI2DDrawData* drawData,
                                   const v2& textPos,
                                   const ImGuiRect* clipRect );
#endif


} // namespace Tac
