#pragma once

#include "SpriteDrawList.h"

#include <memory>
#include <vector>

namespace DarrJorge
{
class Scene;
class CameraComponent;
class LightComponent;
class Mesh;
class IShader;
class ITexture;

class Renderer final
{
public:
    Renderer();
    ~Renderer();

    void render(const Scene& scene);
    void onResize(int width, int height);

private:
    void beginFrame();
    void endFrame();

    // Opaque, lit 3D pass.
    void renderMeshes(const Scene& scene, const CameraComponent& camera, const LightComponent* light);
    // Transparent, unlit 2D pass, sorted by layer and drawn after the opaque pass.
    void renderSprites(const Scene& scene, const CameraComponent& camera);

private:
    std::shared_ptr<Mesh> m_quadMesh;
    std::shared_ptr<IShader> m_spriteShader;
    std::shared_ptr<ITexture> m_whiteTexture;

    // Reused every frame to avoid reallocating.
    std::vector<SpriteDrawItem> m_spriteItems;
};
}  // namespace DarrJorge
