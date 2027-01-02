#include "MaterialFactory.h"
#include "Material.h"
#include "ShaderFactory.h"
#include "TextureFactory.h"
#include "Core/FileUtils.h"

using namespace DarrJorge;

std::shared_ptr<Material> MaterialFactory::createDefault()
{
    auto shader =
        ShaderFactory::createShader(FileUtils::resourcePath("Shaders/vertex.shader"), FileUtils::resourcePath("Shaders/fragment.shader"));

    auto texture = TextureFactory::createFromFile(FileUtils::resourcePath("Textures/brick.png"));

    return std::make_shared<Material>(shader, texture);
}
