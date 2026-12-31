#pragma once

#include "Core/IApplication.h"

namespace DarrJorge
{
class DemoApplication final : public IApplication
{
public:
    [[nodiscard]] ApplicationSettings settings() const override;
    [[nodiscard]] std::unique_ptr<Scene> createInitialScene() override;
};
}  // namespace DarrJorge
