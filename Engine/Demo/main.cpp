#include "Core/Engine.h"
#include "Window/WindowManagerFactory.h"
#include "Window/WindowManager.h"
#include "DemoApplication.h"

using namespace DarrJorge;

int main()
{
    Engine engine(WindowManagerFactory::Create(), std::make_unique<DemoApplication>());
    engine.run();

    return EXIT_SUCCESS;
}