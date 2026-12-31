#include "DemoApplication.h"
#include "Scene/Scene.h"
#include "Scene/SceneFactory.h"

using namespace DarrJorge;

ApplicationSettings DemoApplication::settings() const
{
    ApplicationSettings settings;
    settings.enableEditor = true;
    return settings;
}

std::unique_ptr<Scene> DemoApplication::createInitialScene()
{
    return SceneFactory::createDemoScene();
}
