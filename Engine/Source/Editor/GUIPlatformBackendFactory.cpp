#include "GUIPlatformBackendFactory.h"
#include "IGUIPlatformBackend.h"
#include "Log/Log.h"

// GLFW is the window backend everywhere except Windows built with the native WinAPI backend.
#if !defined(_WIN32) || defined(ENGINE_USE_GLFW)
#define ENGINE_GUI_PLATFORM_GLFW 1
#include "Editor/GLFW/GLFWGUIPlatformBackend.h"
#endif

using namespace DarrJorge;

DEFINE_LOG_CATEGORY_STATIC(LogGUIPlatformBackendFactory);

std::unique_ptr<IGUIPlatformBackend> GUIPlatformBackendFactory::Create(IWindow& window)
{
#if defined(ENGINE_GUI_PLATFORM_GLFW)
    return std::make_unique<GLFWGUIPlatformBackend>(window);
#else
    // Not a compile error: a WinAPI build must still work, just without the editor.
    LOG(LogGUIPlatformBackendFactory, Error, "No ImGui platform backend for the WinAPI window backend yet");
    return nullptr;
#endif
}
