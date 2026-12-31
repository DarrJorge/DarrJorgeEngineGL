#include "GLRendererAPI.h"
#include "GLVertexArray.h"
#include "GLBuffer.h"
#include <glad/glad.h>

using namespace DarrJorge;

void GLRendererAPI::init()
{
    glEnable(GL_DEPTH_TEST);
}

void GLRendererAPI::setClearColor(const Math::Vec4& color)
{
    glClearColor(color.r, color.g, color.b, color.a);
}

void GLRendererAPI::clear()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void GLRendererAPI::drawIndexed(IVertexArray* vertexArray)
{
    if (!vertexArray) return;

    const auto& indexBuffer = vertexArray->getIndexBuffer();
    if (!indexBuffer) return;

    vertexArray->bind();
    glDrawElements(GL_TRIANGLES, indexBuffer->getCount(), GL_UNSIGNED_INT, nullptr);
}

void GLRendererAPI::setViewport(int x, int y, int width, int height)
{
    glViewport(x, y, width, height);
}
void GLRendererAPI::setBlending(bool enabled)
{
    if (enabled)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    else
    {
        glDisable(GL_BLEND);
    }
}

void GLRendererAPI::setDepthWrite(bool enabled)
{
    glDepthMask(enabled ? GL_TRUE : GL_FALSE);
}
