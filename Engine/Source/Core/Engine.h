#pragma once

#include <memory>
#include <string_view>
#include "EngineConfig.h"
#include "Utility.h"
#include "Event/InputEvent.h"

namespace DarrJorge
{
class WindowManager;
class IWindow;
class Renderer;
class Scene;
class EditorLayer;
class IApplication;

class Engine final : public NonCopyable
{
public:
    Engine(std::unique_ptr<WindowManager> windowManager, std::unique_ptr<IApplication> application);
    ~Engine();

    void run();

    static constexpr std::string_view version() { return ENGINE_VERSION_STRING; }

private:
    void onWindowEvent(const InputEvent& event);

    [[nodiscard]] bool editorWantsMouse() const;
    [[nodiscard]] bool editorWantsKeyboard() const;

private:
    const std::unique_ptr<WindowManager> m_windowManager;
    // Declared before the scene and editor so it outlives everything created from it.
    std::unique_ptr<IApplication> m_application;
    std::shared_ptr<IWindow> m_window;
    std::unique_ptr<Renderer> m_renderer;
    std::unique_ptr<Scene> m_scene;
    std::unique_ptr<EditorLayer> m_editorLayer;

    bool m_initialized{false};
};
}  // namespace DarrJorge