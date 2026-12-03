# =============================================================================
# Helper function to introduce a target representing the DirectX Shader Compiler (dxc)
# =============================================================================

# Downloads the prebuilt release from https://github.com/microsoft/DirectXShaderCompiler/releases,
# so every machine compiles shaders with the same version.
#
# To upgrade, change the URL and hash (the release page lists each zip's sha256).
# To use your own dxc instead, configure with -DFETCHCONTENT_SOURCE_DIR_DXC=<folder with bin, inc, lib>
#
# usage: (to link dxc to your `my_cool_target` )
#
#   include( cmake/dxc.cmake )
#   add_dxc_target()
#   target_link_libraries( my_cool_target DXC )
#
# Linking DXC gives dxcapi.h and d3d12shader.h (newer than the Windows SDK ones) and dxcompiler.lib.
# The dlls must also be next to the executable: copy DXC_DLL_PATHS (dxcompiler.dll and dxil.dll).
# Without dxil.dll, IDxcCompiler::Compile warns
# "DXIL.dll not found. Resulting DXIL will not be signed for use in release environments".
# Bad things (shader corruption) may happen if one dll is copied but not the other.

include_guard()
include( FetchContent )

# -----------------------------------------------------------------------------
# Main function to add the target. Sets DXC_DLL_PATHS in the caller's scope.
# -----------------------------------------------------------------------------
function( add_dxc_target )

  FetchContent_Declare( dxc
    URL      https://github.com/microsoft/DirectXShaderCompiler/releases/download/v1.10.2611/dxc_2026_11_26.zip
    URL_HASH SHA256=c3a3a2ae487b80907671eb2b141749a875fe316f50de228d1bf20eb96374f113
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE )
  FetchContent_MakeAvailable( dxc ) # The zip has no CMakeLists.txt, so this only downloads and unzips it

  # GLOBAL, so targets in other directories that link TacDX can resolve DXC
  add_library( DXC SHARED IMPORTED GLOBAL )
  set_target_properties( DXC PROPERTIES
    IMPORTED_IMPLIB               ${dxc_SOURCE_DIR}/lib/x64/dxcompiler.lib
    IMPORTED_LOCATION             ${dxc_SOURCE_DIR}/bin/x64/dxcompiler.dll
    INTERFACE_INCLUDE_DIRECTORIES ${dxc_SOURCE_DIR}/inc )

  set( DXC_DLL_PATHS
       ${dxc_SOURCE_DIR}/bin/x64/dxil.dll
       ${dxc_SOURCE_DIR}/bin/x64/dxcompiler.dll
       PARENT_SCOPE )

endfunction()
