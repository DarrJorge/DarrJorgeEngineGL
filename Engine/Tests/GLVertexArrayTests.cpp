#include <gtest/gtest.h>

#include "GLTestContext.h"

#include "Render/RHI/IBuffer.h"
#include "Render/RHI/IVertexArray.h"
#include "Render/RHI/RenderDevice.h"
#include "Render/RHI/RenderDeviceFactory.h"
#include "Render/Renderer/RenderCommand.h"

#include <iterator>

using namespace DarrJorge;

namespace
{
std::shared_ptr<IVertexArray> createTriangle(RenderDevice& device)
{
    constexpr float vertices[] = {0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
    constexpr uint32_t indices[] = {0, 1, 2};

    // Same order as MeshFactory: buffers are created before they are attached to the vertex array.
    auto vertexArray = device.createVertexArray();
    auto vertexBuffer = device.createVertexBuffer(vertices, sizeof(vertices));
    auto indexBuffer = device.createIndexBuffer(indices, std::size(indices));

    vertexBuffer->setLayout({{VertexSemantic::Position, VertexElementType::Float3}});

    vertexArray->addVertexBuffer(vertexBuffer);
    vertexArray->setIndexBuffer(indexBuffer);
    return vertexArray;
}

GLint boundElementBuffer(const IVertexArray& vertexArray)
{
    vertexArray.bind();
    GLint buffer = 0;
    glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &buffer);
    return buffer;
}

GLint boundVertexArray()
{
    GLint vertexArray = 0;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vertexArray);
    return vertexArray;
}
}  // namespace

class GLVertexArrayTest : public ::testing::Test
{
protected:
    static void SetUpTestSuite() { s_context = std::make_unique<TestUtils::GLTestContext>(); }
    static void TearDownTestSuite() { s_context.reset(); }

    void SetUp() override
    {
        if (!s_context->isValid()) GTEST_SKIP() << "No OpenGL 3.3 context available";
        m_device = RenderDeviceFactory::Create();
    }

    void TearDown() override
    {
        if (s_context->isValid()) TestUtils::GLTestContext::resetState();
    }

    std::unique_ptr<RenderDevice> m_device;

private:
    static inline std::unique_ptr<TestUtils::GLTestContext> s_context;
};

TEST_F(GLVertexArrayTest, IndexBufferCreationDoesNotOverwriteBoundVertexArray)
{
    auto first = createTriangle(*m_device);

    // Leave the first vertex array bound while the second mesh creates its index buffer.
    first->bind();
    auto second = createTriangle(*m_device);

    const GLint firstElements = boundElementBuffer(*first);
    const GLint secondElements = boundElementBuffer(*second);

    EXPECT_NE(firstElements, 0);
    EXPECT_NE(secondElements, 0);
    EXPECT_NE(firstElements, secondElements) << "Creating the second index buffer replaced the first vertex array's index buffer";
}

TEST_F(GLVertexArrayTest, DrawIndexedBindsGivenVertexArray)
{
    auto first = createTriangle(*m_device);
    auto second = createTriangle(*m_device);

    first->bind();
    const GLint firstId = boundVertexArray();
    second->bind();
    const GLint secondId = boundVertexArray();
    ASSERT_NE(firstId, secondId);

    glBindVertexArray(0);

    RenderCommand::drawIndexed(first.get());
    EXPECT_EQ(boundVertexArray(), firstId);

    RenderCommand::drawIndexed(second.get());
    EXPECT_EQ(boundVertexArray(), secondId);
}
