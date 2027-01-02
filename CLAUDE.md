# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project overview

DJEngine (`DarrJorgeEngine`) is a custom C++23 game engine. Current renderer backend is OpenGL (D3D12/Vulkan are
selectable via CMake but unimplemented — selecting them fails at compile time). Windowing works on Windows (GLFW or
native WinAPI), Linux and macOS (GLFW only).

## Working agreement (must follow)

- **Propose, then wait.** Before touching any file, present the proposed solution (what will change and why) and
  wait for explicit approval. Do not create, edit, or delete files until the user confirms — this applies to every
  change, not just large ones.
- **Fit the existing architecture.** Proposals must be the best solution given the architecture below (Window /
  Render / Scene / Event / Log layering) — extend it rather than bypass, duplicate, or work around it.
- **Architecture changes get a separate approval step.** If a task cannot be solved without changing the existing
  architecture, first present a plan of the architectural change on its own (what changes structurally and why) and
  get explicit approval for that plan specifically, before proposing or making the actual implementation.

## Build system

CMake (>=3.28.1) + Conan 2 (`CMakeDeps`/`CMakeToolchain` generators). The root `CMakeLists.txt` picks a Conan
profile from `automation/ConanProfiles/` based on host OS + build type (e.g. `macosDebug`, `windowsRelease`) before
adding the `Engine` subdirectory, which defines the actual targets.

All build actions go through `automation/automation.py` (invoked via `automation/build.sh`, which the root-level
`*.sh`/`*.bat` scripts wrap):

```bash
./generate_project_files.sh   # automation/build.sh generate Debug — CMake configure into build/
./build_debug.sh              # automation/build.sh generate Debug && build Debug
./build_release.sh            # automation/build.sh generate Release && build Release
./format_all_files.sh         # automation/build.sh clang_format — clang-format -i over Engine/ (*.cpp, *.h, *.hpp)
./clean.sh                    # automation/build.sh clean — removes build/
```

On macOS/Linux the generator is Ninja; on Windows it's Visual Studio. Binaries land in `build/bin/`.

CLion uses the same `build/` folder (its bundled cmake, Ninja). The scripts configure with `--fresh`, so after running
them CLion re-reads the project; if the generator in `build/CMakeCache.txt` ever differs, CLion cannot load it (Tools →
CMake → Reset Cache and Reload Project). To rebuild without touching the cache, use `cmake --build build`.

CMake options (set at configure time, e.g. `-DENGINE_RENDERER_API=OpenGL`):
- `ENGINE_USE_GLFW` (Windows only; default ON) — GLFW vs native WinAPI window backend.
- `ENGINE_RENDERER_API` — `OpenGL` (default) | `D3D12` | `Vulkan`.

## Testing

No CTest integration — the test binary is a plain GTest executable built from `Engine/Tests/*.cpp`:

```bash
./build_debug.sh
build/bin/DarrJorgeEngineTestRunner                          # run all tests
build/bin/DarrJorgeEngineTestRunner --gtest_filter=EventTest.*   # run a subset
```

New test files must be added explicitly to the `add_executable(${PROJECT_NAME}TestRunner ...)` call in
`Engine/CMakeLists.txt`.

Tests needing real OpenGL state use `Tests/GLTestContext.h` (hidden GLFW window, 3.3 core context) and `GTEST_SKIP`
when no context can be created.

## Architecture

### Targets
`Engine/CMakeLists.txt` defines three targets sharing one source list (`ENGINE_SOURCES`, with WinAPI files appended
conditionally on `WIN32`):
- `DarrJorgeEngineLib` — static lib, all engine code, `Source/` as public include root.
- `DarrJorgeEngine` — the demo executable (`Demo/main.cpp`, `Demo/DemoApplication`), links the lib + Boost. It is a
  client of the engine, not part of it.
- `DarrJorgeEngineTestRunner` — GTest binary, links the lib + gtest.

New source files must be added to `ENGINE_SOURCES` by hand (no glob).

### Application (`Source/Core/IApplication.h`)
A game implements `IApplication`: `createInitialScene()` (required), plus optional `settings()` (`WindowSettings`,
`enableEditor`), `onUpdate(scene, dt)` and `onShutdown()`. Its `main` does
`Engine(WindowManagerFactory::Create(), std::make_unique<MyGame>()).run()`. `Engine` knows no concrete scene.

### Window layer (`Source/Window`)
`IWindow` is the per-window interface; `WindowManager` is an abstract owner of `WindowId -> IWindow` that tracks
lifecycle (`allWindowsClosed`, `cleanupClosedWindows`) and is subclassed per backend (`GLFW/GLFWWindowManager`,
`WinAPI/WinAPIWindowManager`). `WindowManagerFactory::Create()` picks the concrete manager via preprocessor checks on
`_WIN32`/`__linux__`/`__APPLE__` and `ENGINE_USE_GLFW` — this is the only place backend selection happens. Each
`IWindow` exposes an `Event<const InputEvent&>` that the owner (currently `Engine`) subscribes to for input.
`WindowSettings::vsync` (default on) sets the swap interval.

### Render layer (`Source/Render`)
Two parallel abstractions, both backend-selected via the `ENGINE_RENDERER_API` compile define
(`ENGINE_RENDERER_OPENGL` etc.), OpenGL implementations live under `Source/Render/OpenGL` (`GL*` classes):
- `RHI/` — resource-creation side: `RenderDevice` creates `IShader`/`IVertexBuffer`/`IIndexBuffer`/`IVertexArray`/
  `ITexture`.
- `Renderer/` — draw-call side: `RendererAPI` is the per-backend interface (`clear`, `setClearColor`, `drawIndexed`,
  `setViewport`, `setBlending`, `setDepthWrite`); `RenderCommand` is a static facade dispatching to a single
  `RendererAPI*` instance. `drawIndexed` binds the vertex array itself.
- `Renderer::render(scene)` uses the scene's active camera and draws two passes: opaque lit meshes
  (`MeshRendererComponent`), then sprites (`SpriteRendererComponent`) sorted by layer (`SpriteDrawList`) with alpha
  blending on and depth writes off, restoring both afterwards. The renderer owns the shared quad, the unlit sprite
  shader and a 1x1 white texture.

Resources (`Source/Resource`): `MeshFactory` (cube, quad), `MaterialFactory`, and `ShaderFactory`/`TextureFactory` with
process-wide LRU caches. `Engine::~Engine` clears those caches before the window (GL context) is destroyed. Resource
paths come from the compile-time absolute `ENGINE_RESOURCES_DIR` (not relocatable yet).

### Scene layer (`Source/Scene`)
Not an ECS — plain OOP composition. `Entity` owns its components in an
`unordered_map<ComponentTypeId, unique_ptr<Component>>`; `addComponent<T>`/`getComponent<T>`/`removeComponent<T>` look
up by `ComponentTypeIdGenerator::get<T>()` (no `dynamic_cast`). Components derive from `ComponentBase<Derived>`, get
`owner()` only after `addComponent` (it is null in their constructor), and live in `Scene/Components/`: Transform,
MeshRenderer, SpriteRenderer, Camera, CameraController, Light, Rotator, RigidBody.

`Scene` holds `std::vector<std::shared_ptr<Entity>>`, the active camera/light, and owns an `IPhysicsWorld`. `update`
steps physics, then updates entities. `addObject`/`removeObject` called during `update` are deferred to the end of it
(additions first), so components may spawn or remove entities, including themselves.

`Camera` supports perspective and orthographic projection (`setOrthographic(halfHeight, ...)`).
`CameraControllerComponent` flies in perspective and pans/zooms (scroll) in orthographic.

### Physics layer (`Source/Physics`)
`IPhysicsWorld` (box bodies, `step`, `createBody`/`destroyBody`/`getBodyTransform`) created by `PhysicsWorldFactory`.
The only backend, `Jolt/JoltPhysicsWorld`, uses pimpl: no Jolt header or type leaves its .cpp. Fixed 1/60 s step with an
accumulator. `RigidBodyComponent` creates its body in its constructor, copies the simulated transform into
`TransformComponent` each frame, and destroys the body in its destructor.

### Editor (`Source/Editor`)
`EditorLayer` (ImGui + ImGuizmo) is optional (`ApplicationSettings::enableEditor`) and dropped at runtime when no ImGui
platform backend exists (WinAPI). Scene/Inspector/Console windows, gizmo, Delete to remove the selection (held as a
`weak_ptr`). Menu-bar 3D/2D buttons (`EditorViewMode`) switch the scene's active camera between its saved perspective
view and an orthographic view along -Z, like Unity's 2D toggle.

### Event system (`Source/Event`)
`Event<Args...>` (`Event.h`) is a generic pub/sub type: `add(delegate)` / `add(obj, &Obj::method)` returns an
`EventHandle` for `remove`; `invoke(args...)` fans out to all subscribers. `InputEvent.h` builds on it for window
input: `InputEvent` wraps a `std::variant` of key, mouse button/move/scroll, window resize/close data, consumed via
`std::get_if` (see `Engine::onWindowEvent`).

### Logging (`Source/Log`)
`Log` is a singleton wrapping spdlog. Declare a category once per translation unit with
`DEFINE_LOG_CATEGORY_STATIC(Name)`, then log with `LOG(Name, Verbosity, "fmt {}", args...)` or `LOG_DEBUG(...)` (adds
source location). Verbosity below `c_minVerbosity` is compiled out via `if constexpr`.

### Frame loop
`Engine::run()` (`Core/Engine.cpp`) loops until `WindowManager::allWindowsClosed()`: computes `deltaTime`, calls
`IApplication::onUpdate`, `Scene::update`, `Renderer::render(scene)`, `EditorLayer::render(scene)` (if enabled), then
`WindowManager::update()`. Input reaches the scene only when the editor does not capture it.

### Utility (`Source/Core/Utility.h`)
`NonCopyable`/`NonMoveable` base classes and `PLATFORM_BREAK()` (compiler-specific trap/debugbreak) are shared
building blocks used across the codebase.

## Code style

`.clang-format` (Microsoft base, 4-space indent, Allman braces, 140-col limit, left-aligned pointers,
`AccessModifierOffset: -4`) is the source of truth — run `./format_all_files.sh` rather than hand-formatting. Class
member fields use an `m_` prefix, static members `s_`, constants `c_`.
