#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "Render/Renderer/RenderCommand.h"
#include "Resource/ShaderFactory.h"
#include "Resource/TextureFactory.h"

namespace DarrJorge::TestUtils
{
// Hidden window with an OpenGL 3.3 core context for tests that need real GL state.
// isValid() is false where no context can be created (e.g. headless CI); tests should GTEST_SKIP then.
class GLTestContext
{
public:
    GLTestContext()
    {
        if (!glfwInit()) return;
        m_glfwInitialized = true;

        glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);

        m_window = glfwCreateWindow(c_size, c_size, "GLTestContext", nullptr, nullptr);
        if (!m_window) return;

        glfwMakeContextCurrent(m_window);
        if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
        {
            glfwDestroyWindow(m_window);
            m_window = nullptr;
            return;
        }

        RenderCommand::init();
        RenderCommand::setViewport(0, 0, c_size, c_size);
    }

    ~GLTestContext()
    {
        // Cached GL objects belong to this context; a later context must not reuse them.
        ShaderFactory::clearCache();
        TextureFactory::clearCache();

        if (m_window) glfwDestroyWindow(m_window);
        if (m_glfwInitialized) glfwTerminate();
    }

    GLTestContext(const GLTestContext&) = delete;
    GLTestContext& operator=(const GLTestContext&) = delete;

    [[nodiscard]] bool isValid() const { return m_window != nullptr; }

    static void resetState()
    {
        glBindVertexArray(0);
        while (glGetError() != GL_NO_ERROR)
        {
        }
    }

    static constexpr int c_size = 64;

private:
    GLFWwindow* m_window{nullptr};
    bool m_glfwInitialized{false};
};
}  // namespace DarrJorge::TestUtils
