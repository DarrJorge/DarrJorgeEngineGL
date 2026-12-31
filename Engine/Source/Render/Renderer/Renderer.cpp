#include "Renderer.h"
#include "Log/Log.h"
#include "Render/RHI/IBuffer.h"
#include "Render/RHI/IVertexArray.h"
#include "RenderCommand.h"
#include "Scene/Scene.h"
#include "Scene/Entity.h"
#include "Scene/Components/CameraComponent.h"
#include "Scene/Components/TransformComponent.h"
#include "Scene/Components/MeshRendererComponent.h"
#include "Scene/Components/LightComponent.h"
#include "Resource/Material.h"
#include "Resource/Mesh.h"
#include "Render/RHI/IShader.h"
#include "Render/RHI/ITexture.h"
#include "Render/RHI/RenderDevice.h"
#include "Render/RHI/RenderDeviceFactory.h"
#include "Scene/Components/SpriteRendererComponent.h"
#include "Resource/MeshFactory.h"
#include "Resource/ShaderFactory.h"
#include "EngineConfig.h"

#include <glm/gtc/type_ptr.hpp>

using namespace DarrJorge;

DEFINE_LOG_CATEGORY_STATIC(LogRenderer);

Renderer::Renderer()
{
    RenderCommand::init();

    m_quadMesh = MeshFactory::createQuad();
    m_spriteShader = ShaderFactory::createShader(std::string(ENGINE_RESOURCES_DIR) + "/Shaders/sprite.vertex.shader",
        std::string(ENGINE_RESOURCES_DIR) + "/Shaders/sprite.fragment.shader");

    constexpr unsigned char c_whitePixel[] = {255, 255, 255, 255};
    m_whiteTexture = RenderDeviceFactory::Create()->createTexture(c_whitePixel, 1, 1, TextureFormat::RGBA8);

    LOG(LogRenderer, Display, "Renderer construct ");
}

Renderer::~Renderer() {}

void Renderer::beginFrame()
{
    RenderCommand::setClearColor({0.2f, 0.3f, 0.3f, 1.0f});
    RenderCommand::clear();
}

void Renderer::render(const Scene& scene)
{
    beginFrame();

    const CameraComponent* camera = scene.activeCamera();
    if (!camera)
    {
        LOG(LogRenderer, Warning, "No active camera set on Scene; skipping draw.");
        endFrame();
        return;
    }

    renderMeshes(scene, *camera, scene.activeLight());
    renderSprites(scene, *camera);

    endFrame();
}

void Renderer::renderMeshes(const Scene& scene, const CameraComponent& camera, const LightComponent* light)
{
    for (auto& entity : scene.entities())
    {
        auto* transform = entity->getComponent<TransformComponent>();
        auto* meshRenderer = entity->getComponent<MeshRendererComponent>();

        if (!transform || !meshRenderer) continue;

        auto& mesh = meshRenderer->mesh();
        auto& material = meshRenderer->material();
        auto& shader = material.shader();

        shader.bind();

        shader.setMat4("model", glm::value_ptr(transform->matrix()));
        shader.setMat4("view", glm::value_ptr(camera.viewMatrix()));
        shader.setMat4("projection", glm::value_ptr(camera.projectionMatrix()));

        if (light)
        {
            const glm::vec3 toLight = -light->direction();
            shader.setVec3("u_lightDirection", toLight.x, toLight.y, toLight.z);
            shader.setVec3("u_lightColor", light->color().x, light->color().y, light->color().z);
            shader.setFloat("u_ambientStrength", light->ambientStrength());
        }

        if (auto* texture = material.texture())
        {
            texture->bind(0);
            shader.setInt("u_texture", 0);
        }

        RenderCommand::drawIndexed(mesh.vertexArray());
    }
}

void Renderer::renderSprites(const Scene& scene, const CameraComponent& camera)
{
    m_spriteItems.clear();
    for (const auto& entity : scene.entities())
    {
        const auto* sprite = entity->getComponent<SpriteRendererComponent>();
        const auto* transform = entity->getComponent<TransformComponent>();
        if (sprite && transform)
        {
            m_spriteItems.push_back({sprite, transform});
        }
    }

    if (m_spriteItems.empty() || !m_quadMesh || !m_spriteShader) return;

    sortSpritesByLayer(m_spriteItems);

    // Depth test stays on so opaque geometry in front still hides sprites; depth writes are off so
    // overlapping sprites are ordered purely by layer.
    RenderCommand::setBlending(true);
    RenderCommand::setDepthWrite(false);

    IShader& shader = *m_spriteShader;
    shader.bind();
    shader.setMat4("view", glm::value_ptr(camera.viewMatrix()));
    shader.setMat4("projection", glm::value_ptr(camera.projectionMatrix()));
    shader.setInt("u_texture", 0);

    for (const auto& [sprite, transform] : m_spriteItems)
    {
        shader.setMat4("model", glm::value_ptr(transform->matrix()));

        const glm::vec4& color = sprite->color();
        shader.setVec4("u_color", color.r, color.g, color.b, color.a);

        const ITexture* texture = sprite->texture() ? sprite->texture() : m_whiteTexture.get();
        if (texture)
        {
            texture->bind(0);
        }

        RenderCommand::drawIndexed(m_quadMesh->vertexArray());
    }

    RenderCommand::setDepthWrite(true);
    RenderCommand::setBlending(false);
}

void Renderer::endFrame() {}

void Renderer::onResize(int width, int height)
{
    RenderCommand::setViewport(0, 0, width, height);
}
