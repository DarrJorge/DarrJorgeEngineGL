#include "Engine.h"
#include "IApplication.h"
#include "Window/WindowManager.h"
#include "Window/IWindow.h"
#include "Render/Renderer/Renderer.h"
#include "Scene/Scene.h"
#include "Editor/EditorLayer.h"
#include "Resource/ShaderFactory.h"
#include "Resource/TextureFactory.h"
#include "Log/Log.h"

#include <chrono>

using namespace DarrJorge;

DEFINE_LOG_CATEGORY_STATIC(LogEngine)

Engine::Engine(std::unique_ptr<WindowManager> windowManager, std::unique_ptr<IApplication> application)
    : m_windowManager(std::move(windowManager)), m_application(std::move(application))
{
    LOG(LogEngine, Display, "Initializing {}, version: {}", ENGINE_TITLE_STRING, version());

    if (!m_application)
    {
        LOG(LogEngine, Error, "No application provided.");
        return;
    }

    const ApplicationSettings settings = m_application->settings();

    const auto result = m_windowManager->createWindow(settings.window);
    if (!result)
    {
        LOG(LogEngine, Error, "Failed to create main window.");
        return;
    }

    if (auto window = m_windowManager->getWindowById(result.value()))
    {
        const std::string title =
            settings.window.title.empty() ? std::format("{}, version: {}", ENGINE_TITLE_STRING, version()) : settings.window.title;
        window->setTitle(title);
        window->windowEvent().add(this, &Engine::onWindowEvent);

        if (settings.enableEditor)
        {
            m_editorLayer = std::make_unique<EditorLayer>(*window);
            if (!m_editorLayer->isValid())
            {
                LOG(LogEngine, Warning, "Editor is not supported with this window/renderer backend; running without it.");
                m_editorLayer.reset();
            }
        }
        m_window = window;
    }

    m_renderer = std::make_unique<Renderer>();

    m_scene = m_application->createInitialScene();
    if (!m_scene)
    {
        LOG(LogEngine, Error, "Application did not provide an initial scene.");
        return;
    }

    m_initialized = true;
}

Engine::~Engine()
{
    // Everything holding GPU resources must go while the window (and its graphics context) is still alive;
    // the window and window manager are destroyed after this body, as members.
    m_editorLayer.reset();
    m_scene.reset();
    m_renderer.reset();

    // The factory caches are process-wide statics and would otherwise release GPU objects after the context is gone.
    ShaderFactory::clearCache();
    TextureFactory::clearCache();
}

void Engine::run()
{
    if (!m_initialized) return;

    auto m_lastTimePoint = std::chrono::high_resolution_clock::now();

    while (!m_windowManager->allWindowsClosed())
    {
        const auto now = std::chrono::high_resolution_clock::now();
        const auto deltaTime = std::chrono::duration<float>(now - m_lastTimePoint).count();
        m_lastTimePoint = now;

        m_application->onUpdate(*m_scene, deltaTime);
        m_scene->update(deltaTime);

        m_renderer->render(*m_scene);
        if (m_editorLayer)
        {
            m_editorLayer->render(*m_scene);
        }

        m_windowManager->update();
    }

    m_application->onShutdown();
}

bool Engine::editorWantsMouse() const
{
    return m_editorLayer && m_editorLayer->wantsCaptureMouse();
}

bool Engine::editorWantsKeyboard() const
{
    return m_editorLayer && m_editorLayer->wantsCaptureKeyboard();
}

void Engine::onWindowEvent(const InputEvent& event)
{
    if (auto* data = std::get_if<MouseScrollEventData>(&event.data))
    {
        if (!editorWantsMouse())
        {
            m_scene->onMouseScroll(data->yOffset);
        }
    }
    else if (auto* data = std::get_if<MouseMoveEventData>(&event.data))
    {
        if (!editorWantsMouse())
        {
            m_scene->onMouseMove(data->x, data->y);
        }
    }
    else if (auto* data = std::get_if<KeyEventData>(&event.data))
    {
        if (!editorWantsKeyboard())
        {
            m_scene->onKeyEvent(data->key, data->action);
        }
    }
    else if (auto* data = std::get_if<MouseButtonEventData>(&event.data))
    {
        if (data->button == MouseButton::Right)
        {
            if (data->action == KeyAction::Released)
            {
                m_window->setCursorMode(CursorMode::Normal);
                m_scene->onMouseButton(data->button, data->action);
            }
            else if (!editorWantsMouse())
            {
                m_window->setCursorMode(CursorMode::Disabled);
                m_scene->onMouseButton(data->button, data->action);
            }
        }
    }
    else if (auto* data = std::get_if<WindowResizeEventData>(&event.data))
    {
        m_renderer->onResize(data->width, data->height);
        m_scene->onResize(data->width, data->height);
    }
    else if (std::get_if<WindowCloseEventData>(&event.data))
    {
        LOG(LogEngine, Display, "Window with id={} closed!", event.windowId.value);
    }
}
