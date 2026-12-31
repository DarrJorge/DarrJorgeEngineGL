#pragma once

#include "Window/IWindow.h"
#include <memory>

namespace DarrJorge
{
class Scene;

struct ApplicationSettings
{
    WindowSettings window{};
    bool enableEditor{false};
};

// Entry point for a game built on the engine: the engine owns the frame loop, the application supplies content.
class IApplication
{
public:
    virtual ~IApplication() = default;

    [[nodiscard]] virtual ApplicationSettings settings() const { return {}; }
    [[nodiscard]] virtual std::unique_ptr<Scene> createInitialScene() = 0;

    // Called every frame before the scene is updated.
    virtual void onUpdate(Scene& scene, float deltaTime) {}
    virtual void onShutdown() {}
};
}  // namespace DarrJorge
