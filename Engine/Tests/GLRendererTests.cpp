#include <gtest/gtest.h>

#include "GLTestContext.h"

#include "Render/Renderer/Renderer.h"
#include "Scene/Scene.h"
#include "Scene/Entity.h"
#include "Scene/Components/CameraComponent.h"
#include "Scene/Components/SpriteRendererComponent.h"
#include "Scene/Components/TransformComponent.h"

#include <array>

using namespace DarrJorge;

namespace
{
// Offscreen colour + depth target, so read-back does not depend on the hidden window's default framebuffer.
class OffscreenTarget
{
public:
    OffscreenTarget()
    {
        constexpr int size = TestUtils::GLTestContext::c_size;

        glGenRenderbuffers(1, &m_color);
        glBindRenderbuffer(GL_RENDERBUFFER, m_color);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, size, size);

        glGenRenderbuffers(1, &m_depth);
        glBindRenderbuffer(GL_RENDERBUFFER, m_depth);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, size, size);

        glGenFramebuffers(1, &m_framebuffer);
        glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, m_color);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_depth);
    }

    ~OffscreenTarget()
    {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glDeleteFramebuffers(1, &m_framebuffer);
        glDeleteRenderbuffers(1, &m_depth);
        glDeleteRenderbuffers(1, &m_color);
    }

    [[nodiscard]] bool isComplete() const { return glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE; }

    [[nodiscard]] static std::array<GLubyte, 4> centrePixel()
    {
        std::array<GLubyte, 4> pixel{};
        constexpr int centre = TestUtils::GLTestContext::c_size / 2;
        glReadPixels(centre, centre, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel.data());
        return pixel;
    }

private:
    GLuint m_framebuffer{0};
    GLuint m_color{0};
    GLuint m_depth{0};
};

void addSprite(Scene& scene, const glm::vec4& color, int layer)
{
    auto entity = std::make_shared<Entity>();
    auto& transform = entity->addComponent<TransformComponent>();
    transform.setScale({2.0f, 2.0f, 1.0f});  // covers the whole 2x2 orthographic view
    entity->addComponent<SpriteRendererComponent>(nullptr, color, layer);
    scene.addObject(entity);
}

void addOrthographicCamera(Scene& scene)
{
    auto entity = std::make_shared<Entity>();
    auto& camera = entity->addComponent<CameraComponent>();
    camera.setOrthographic(1.0f, 1.0f, 0.1f, 100.0f);
    camera.setPosition({0.0f, 0.0f, 10.0f});
    scene.addObject(entity);
    scene.setActiveCamera(entity);
}
}  // namespace

class GLRendererTest : public ::testing::Test
{
protected:
    static void SetUpTestSuite() { s_context = std::make_unique<TestUtils::GLTestContext>(); }
    static void TearDownTestSuite() { s_context.reset(); }

    void SetUp() override
    {
        if (!s_context->isValid()) GTEST_SKIP() << "No OpenGL 3.3 context available";
    }

    void TearDown() override
    {
        if (s_context->isValid()) TestUtils::GLTestContext::resetState();
    }

private:
    static inline std::unique_ptr<TestUtils::GLTestContext> s_context;
};

TEST_F(GLRendererTest, SpritesAreBlendedInLayerOrderAndStateIsRestored)
{
    OffscreenTarget target;
    ASSERT_TRUE(target.isComplete());

    Renderer renderer;
    Scene scene;
    addOrthographicCamera(scene);

    // Added in reverse layer order: if the renderer did not sort, the opaque red one would be drawn last and hide the blue one.
    addSprite(scene, glm::vec4{0.0f, 0.0f, 1.0f, 0.5f}, 1);
    addSprite(scene, glm::vec4{1.0f, 0.0f, 0.0f, 1.0f}, 0);

    TestUtils::GLTestContext::resetState();
    renderer.render(scene);

    EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));

    // Half-transparent blue over opaque red.
    const auto pixel = OffscreenTarget::centrePixel();
    EXPECT_NEAR(pixel[0], 128, 2) << "red";
    EXPECT_NEAR(pixel[1], 0, 2) << "green";
    EXPECT_NEAR(pixel[2], 128, 2) << "blue";

    // The sprite pass must not leak its render state into the next frame's opaque pass or the editor.
    EXPECT_FALSE(glIsEnabled(GL_BLEND));

    GLboolean depthWrite = GL_FALSE;
    glGetBooleanv(GL_DEPTH_WRITEMASK, &depthWrite);
    EXPECT_EQ(depthWrite, GL_TRUE);
}
