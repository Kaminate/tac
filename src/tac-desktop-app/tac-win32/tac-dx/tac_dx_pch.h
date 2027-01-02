#pragma once

// Keep in sync with tac_win32.h --- begin
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>
#include <Windowsx.h>
#undef CreateWindow
// Keep in sync with tac_win32.h --- end

#include <unknwn.h>
#include <d3d12.h>
#include <d3d12shader.h>
#include <dxgi1_6.h>
#include <dxcapi.h> // (include after d3d12.h)

#include <mutex> // pulls in <memory>, <cstring>, other stl internals, etc

