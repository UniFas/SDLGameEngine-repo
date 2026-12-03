# Xenon Clone: Engine and Graphics Project Report

**Francisco**  
Games and Multimedia, ESTG - Instituto Politecnico de Leiria  
Advanced Game Programming Topics and Computer Graphics  
Academic year 2026/27  
Professor Gustavo Reis

## 1. Introduction

This project is a small C++20 2D game engine and a playable vertical shooter called **Xenon Clone**. It combines work for Advanced Game Programming Topics (ATGP), especially engine boundaries, ownership, input, and physics, with work for Computer Graphics (CG), especially an OpenGL 3.3 core sprite pipeline, sprite-sheet UV selection, transforms, and parallax. The repository builds two CMake targets: `SDLGameEngine`, a static engine library, and `Shooter`, the game executable. There is no Platformer target.

The project was completed individually; the professors confirmed that individual work is accepted.

The engine uses SDL3 for the window, events, BMP loading, and gamepads; OpenGL 3.3 core with GLAD for drawing; GLM for matrices; Box2D 3 for overlap detection and movement; and vcpkg manifest mode for dependencies. The checked-in `CMakePresets.json` supplies the default configure preset and Debug, Release, and AddressSanitizer build presets. CMake chooses the default generator available on the host. From a configured Windows developer terminal with `VCPKG_ROOT` set, the build commands are:

```powershell
cmake --preset default
cmake --build --preset debug
```

Run `build\Shooter\Debug\Shooter.exe`. Build the optimized version with `cmake --build --preset release`. The ASan preset is only for diagnostic runs: `cmake --preset asan`, `cmake --build --preset asan`, then `build-asan\Shooter\Debug\Shooter.exe --smoke-seconds 60` for an automatic exit. See the repository README for prerequisites and setup commands.

The design follows the course references' emphasis on clear ownership, a private platform implementation, reproducible tool setup, and an engine-owned entry point. The implementation and results below are described from the current source and the test history available in this project session. Incomplete tests and features are called out rather than inferred.

## 2. Game Engine (ATGP)

### Class diagram

The diagram source is `docs/engine-class-diagram.mmd`; the PNG is rendered from that classDiagram source by `docs/build_report.py` and embedded in this PDF. Solid diamonds indicate ownership, arrows with hollow triangles indicate inheritance, and dashed arrows indicate use or callbacks. `unique_ptr` ownership is marked on the relevant edges.

![Engine and game class diagram](engine-class-diagram.png)

### Game loop and update/render separation

`Engine::run` first polls the input state and calls `Level::update(0)` once so the level can install its queued starting actors. Each frame then handles quit/resize events, updates input, measures elapsed wall time, clamps it to `EngineConfig::max_accumulated_time`, and adds it to an accumulator. For every `EngineConfig::fixed_timestep` interval, the engine calls `Level::update`; only after simulation steps does it clear the frame, call `Level::render`, and swap the SDL OpenGL window. The default fixed step is `1/60` second and the accumulator cap is 0.25 seconds (`SDLGameEngine/include/engine/EngineConfig.h`, lines 11-12). `Level::update` updates actors, steps physics, synchronizes actors from physics, delivers sensor events, and applies spawn/destroy queues. The separate render pass draws the background first because it is the first actor installed in `ShooterLevel`.

The fixed step makes Box2D receive a consistent timestep rather than a variable display-frame interval. The cap prevents a very long pause from accumulating an unbounded catch-up backlog. This is a simple accumulator loop; it has no render interpolation. The source order is in `SDLGameEngine/src/Engine.cpp` lines 68-119 and `SDLGameEngine/src/Level.cpp` lines 45-74.

### Resource management and RAII

RAII ties each acquired resource to an object whose destructor releases it. The implementation wrappers and their responsibilities are:

| Wrapper | Owned resource / responsibility |
|---|---|
| `Engine` / `Engine::Impl` | Engine owns Impl through `std::unique_ptr`. Impl owns SDL context, window, GL context, input manager, and renderer members. |
| `SdlContext` | SDL subsystem lifetime; destructor calls `SDL_Quit`. Local `SdlInitGuard` rolls back a successful init if constructor setup later throws. |
| `Window` | `SDL_Window*`; calls `SDL_DestroyWindow`. |
| `GLContext` | SDL GL context; destructor calls `SDL_GL_DestroyContext`. Local `ContextHandle` cleans up if context loader setup throws. |
| `GLRenderer` | Owns `VertexArrayHandle` and `BufferHandle` RAII members, its `ResourceManager`, and a reference to the cached shader. The handles acquire in member order and release in destructors; there is no EBO in this renderer. |
| `Shader` | Linked OpenGL program. Local `ShaderHandle` and `ProgramHandle` own temporary shader/program handles until successful linking transfers the program. |
| `Texture` | OpenGL texture. `SurfacePointer` is a `unique_ptr<SDL_Surface>` alias with SDL destroyer; `SurfaceLock` unlocks a locked BMP surface. |
| `ResourceManager` | Owns cached `Texture` and `Shader` values through `unique_ptr`. |
| `InputManager` | Pimpl owns SDL gamepads through `GamepadHandle` (`unique_ptr` with `GamepadDeleter`). Another `unique_ptr` frees the gamepad ID array with `SDL_free`. |
| `PhysicsWorld` | Pimpl owns `WorldHandle` and a map of `BodyHandle` values. Member destruction order destroys bodies before the world. |
| `Level` | Owns `PhysicsWorld`, active actors, and pending spawn actors; queued destroy pointers are non-owning and short-lived. |

The member declaration and destruction order is intentional: `Engine::Impl` destroys the renderer and GL context before its window and SDL context; `PhysicsWorld::Impl` destroys body handles before its world. Actor bodies are also removed before an actor is erased. `VertexArrayHandle` and `BufferHandle` are non-copyable RAII owners acquired as `GLRenderer` members after its resource manager and shader reference. If a later member or constructor-body operation throws, C++ destroys the already-constructed handles in reverse order. The local guards also provide rollback for SDL, context, shader and program resources they wrap. Relevant code is in `Engine.cpp`, `SdlContext.cpp`, `Window.cpp`, `GLContext.cpp`, `GLRenderer.cpp`, `GLHandles.h/.cpp`, `Shader.cpp`, `Texture.cpp`, `InputManager.cpp`, `PhysicsWorld.cpp`, and `Level.cpp`.

### ResourceManager cache

`ResourceManager` resolves relative resource paths against the executable directory returned by `SDL_GetBasePath`, normalizes the path, and keys its texture map by that resolved path. The shader cache uses the resolved vertex and fragment paths as a combined key. The generated star layer is cached under `@generated/star-layer`. `GLRenderer` requests `assets/Ship1.bmp` twice during setup, checks that both references are identical, then emits `[debug] ResourceManager cache verified: Ship1.bmp loaded once (two requests).` (`SDLGameEngine/src/GLRenderer.cpp`, lines 76-83). This is a small runtime assertion of cache reuse, not a standalone automated unit test.

### Renderer abstraction

The public `Renderer` interface (`SDLGameEngine/include/engine/Renderer.h`) contains only game-facing data types and virtual draw operations: frame begin, resize, sprite draw, and scrolling-layer draw. `GLRenderer` implements it in `SDLGameEngine/src/`. Game actors use `Renderer&` and `TextureWrap`, not OpenGL calls or handles. This keeps rendering policy replaceable and prevents the game target from depending on OpenGL APIs directly.

### InputManager: actions, axes, and gamepads

`InputManager` exposes engine-side `Key`, `GamepadButton`, `GamepadAxis`, `bind_action`, and `bind_axis`. Its SDL implementation maps arrow keys and WASD to movement axes and Space/South to fire (`Shooter/ShooterGame.cpp`, lines 22-29). A left stick is read with a 0.18 dead zone; D-pad buttons also contribute to the movement axes. SDL gamepad added/removed events open and close recognized pads (`SDLGameEngine/src/InputManager.cpp`, lines 103-128 and 235-258). Input events are polled before each simulation batch, and current keyboard/gamepad states are queried during actor updates.

Hot-plug behavior is present in code, but connecting or removing a controller while the game is running has not been tested. A physical controller was tested for movement and firing with the South button.

### Level/Actor ownership and deferred queues

`Level` owns active actors using `std::vector<std::unique_ptr<Actor>>`. Actors request creation via `spawn(std::unique_ptr<Actor>)` and destruction via `destroy(Actor&)`. Spawn requests are kept in a separate `spawn_queue_`; destroy requests store non-owning pointers to actors that remain owned until the safe point. After the actor loop and Box2D event callbacks complete, `apply_queues` removes queued actors and their physics bodies, then adds queued actors and calls `on_added`. Duplicate destruction requests are ignored and requests for actors the level does not own throw (`SDLGameEngine/src/Level.cpp`, lines 19-43, 87-108).

This prevents vector erasure or actor deallocation while the level is iterating or while it is handling the event array returned after the physics step. The pointer queue is safe only while the owning actor remains in `actors_`; the queue is cleared immediately after application. `Level` filters callbacks for actors already marked for destruction, avoiding a second callback against an actor scheduled for removal.

### Animation system

`AnimationClip` stores a frame-index list, frame duration, and looping flag. `Animator::update(delta)` consumes elapsed time, moves through the list, wraps looping clips, or holds the last frame and returns `true` once when a one-shot clip finishes. `PlayerShip` switches among `idle` frame 3, left frames 0-2, and right frames 4-6. Enemy clips use their full sheet frame ranges and loop. Explosion uses all ten frames from `explode64.bmp` once, then queues itself for deletion. This avoids embedding per-frame timing logic in the renderer; frame selection stays with the actor animation state (`Animation.h`, `Animator.h`, `Animator.cpp`, `Shooter/PlayerShip.cpp`, `Shooter/GameActors.cpp`).

### Box2D integration and collision policy

`PhysicsWorld` hides Box2D types behind a Pimpl. Its one conversion constant is `kPixelsPerMeter = 100.0F` in `SDLGameEngine/src/PhysicsWorld.cpp`, lines 8-12. Box2D positions and velocities are converted at the API boundary. The world is stepped with the accumulator's fixed timestep and four substeps (`b2World_Step(..., delta, 4)`).

The categories are `Player`, `PlayerMissile`, `Enemy`, and `EnemyProjectile` (`PhysicsWorld.h`, lines 11-17). The player mask accepts enemies and enemy projectiles; enemy mask accepts player and player missiles; player missile mask accepts enemies only; enemy projectile mask accepts player only. Every shape stores its `Actor*` in user data. The implementation enables sensor events on shapes and reads `b2World_GetSensorEvents` after the step. Gameplay bodies are kinematic with zero gravity scale. Kinematic movement is driven by code-set velocities; sensor shapes deliver overlap events without physical collision response. The ship/enemy pair therefore damages the ship on overlap while leaving the enemy's direction and motion unchanged. The source does not use a solid ship/enemy contact callback path.

Collision callbacks spawn explosions and mark actors for later deletion through `Level`; they do not delete objects while Box2D is stepping. Player health starts at 3 and is stored in `PlayerShip`; an overlap causes one damage and starts a one-second invulnerability period. At zero, the ship queues an explosion and a two-second `RespawnTimer`; the timer creates a full-health ship with 1.25 seconds initial invulnerability. These values are code constants/member initializers, not a configurable gameplay settings system. Health is not displayed on screen.

### Engine-owned `main()` and inversion of control

`SDLGameEngine/src/EntryPoint.cpp` owns `main()`. It calls the game-provided `create_game()` factory, reads `Game::config()`, constructs the engine, calls `Game::setup`, obtains the first level, and gives it to `Engine::run`. The game supplies policy and content; the engine controls startup, event processing, frame order, and shutdown. Defining another `main()` in the game would collide with the engine entry point at link time. A subtler configuration failure is possible if the game target is not linked against the engine: its `create_game` definition will not satisfy the engine entry point's required factory symbol.

`Engine` and `InputManager` use Pimpl so SDL/GL platform implementation details do not leak through these public types. The public engine headers have no SDL, GLAD/OpenGL, Box2D, or GLM includes.

### PRIVATE linking rule

The engine links SDL3, Box2D, GLAD, and GLM with `PRIVATE` in `SDLGameEngine/CMakeLists.txt`. The Shooter target links only to `SDLGameEngine`. Its include search path exposes `SDLGameEngine/include`, not vcpkg's dependency headers, so a Shooter source that includes `<SDL3/SDL.h>` fails to find the header. The negative compile check previously produced MSVC `C1083: Cannot open include file: 'SDL3/SDL.h': No such file or directory`.

For a static library, CMake may still carry private link dependencies through the final link interface as link-only requirements. Therefore `PRIVATE` is an API/include-boundary rule here, not a claim that the final executable has no dependency linkage to SDL3, Box2D, GLAD, or GLM.

## 3. Rendering Pipeline (CG)

### OpenGL 3.3 core setup and quad buffers

`SdlContext` requests an OpenGL 3.3 core profile. `GLContext` creates it and loads entry points with GLAD. `GLRenderer` creates one VAO and one VBO containing six interleaved vertices for two triangles. Each vertex has a 2D position and 2D texture coordinate. Attribute location 0 reads position; location 1 reads UVs. Reusing the quad means per-draw changes are limited to uniforms, texture, and model transform.

The renderer enables blending with `glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)`. BMPs are converted to RGBA on the CPU. Pixels exactly matching RGB `(255, 0, 255)` receive alpha zero before upload; other pixels retain their converted alpha. This avoids sampling magenta as an opaque background color and avoids an extra shader color-key test. Textures use nearest filtering for pixel-art sprites. Half-texel inset in sprite UV bounds reduces bleeding from neighboring cells. There is no mipmapping.

### Shaders and uniforms

Current vertex shader (`SDLGameEngine/shaders/sprite.vert`):

```glsl
#version 330 core

layout (location = 0) in vec2 aPosition;
layout (location = 1) in vec2 aTexCoords;

uniform mat4 uProjection;
uniform mat4 uModel;
uniform vec4 uUVRect;

out vec2 vTexCoords;

void main()
{
    gl_Position = uProjection * uModel * vec4(aPosition, 0.0, 1.0);
    vTexCoords = mix(uUVRect.xy, uUVRect.zw, aTexCoords);
}
```

`#version` selects GLSL 3.30. The two fixed attribute locations match the VAO declarations. `uProjection` converts logical pixel coordinates to clip coordinates; `uModel` places, rotates, and scales the shared quad. `uUVRect` gives the selected texture region's min and max corners. `out vTexCoords` passes the interpolated, remapped UV into the fragment stage. The first `main` line transforms each vertex; the second line maps unit-quad UVs into the selected frame or scroll range.

Current fragment shader (`SDLGameEngine/shaders/sprite.frag`):

```glsl
#version 330 core

in vec2 vTexCoords;

uniform sampler2D uTexture;

out vec4 fragmentColor;

void main()
{
    fragmentColor = texture(uTexture, vTexCoords);
}
```

It samples the bound 2D texture at the interpolated UV and writes the sampled RGBA value. Blending then combines it with the already-rendered scene. `Shader` compiles and links the files at startup. On failure it throws an exception naming the shader file(s) and includes the OpenGL shader/compiler or program/linker info log; temporary shader/program handles clean up through RAII (`Shader.cpp`, lines 53-105 and 109-138).

### Sprite-sheet UV rectangle math

In `GLRenderer::draw_sprite`, the actual names are `frame_index`, `frame_width`, `frame_height`, `columns`, `rows`, and `texture.width()/height()`. For a valid frame:

```text
column = frame_index % columns
row    = frame_index / columns
half_texel_x = 0.5 / texture.width()
half_texel_y = 0.5 / texture.height()
u_min = column * frame_width / texture.width() + half_texel_x
u_max = (column + 1) * frame_width / texture.width() - half_texel_x
v_min = row * frame_height / texture.height() + half_texel_y
v_max = (row + 1) * frame_height / texture.height() - half_texel_y
```

This row-major rule matches `vTexCoords = mix(uUVRect.xy, uUVRect.zw, aTexCoords)`. `draw_sprite` checks the supplied frame index and requires the actual texture dimensions to match `columns * frame_width` by `rows * frame_height`. The half-texel margins reduce adjacent-frame seams with the current nearest filter.

### Orthographic projection and model transforms

On a resize, the renderer sets a centered viewport that preserves the logical aspect ratio and recomputes the projection (`GLRenderer::resize`, `update_projection`). The call is:

```cpp
glm::ortho(0.0F, static_cast<float>(logical_width_),
           static_cast<float>(logical_height_), 0.0F, -1.0F, 1.0F)
```

At the project's 640 by 480 logical size, this is the following mathematical matrix (row display; GLM stores its matrix column-major):

```text
[ 1/320       0       0  -1 ]
[     0  -1/240       0   1 ]
[     0       0      -1   0 ]
[     0       0       0   1 ]
```

It maps x=0 to the left clip edge and x=640 to the right; y=0 maps to the top and y=480 to the bottom. For each sprite the code composes `model = T * R * S`: translate to `center`, rotate around Z, then scale the unit quad by frame width and height times the requested scale. The quad vertices range from -0.5 to +0.5, so its local origin/pivot is its center. In column-vector evaluation, scale acts first, then rotate, then translate. `EnemyProjectile` uses this rotation, initializing its angle from velocity and adding `5.0 * delta_seconds` radians each update.

### Parallax layers

`ShooterBackground` is inserted before the ship and spawner, so it renders behind later actors. It draws `assets/galaxy2.bmp` at 7 pixels/second with `TextureWrap::MirroredRepeat` and the generated `@generated/star-layer` at 29 pixels/second with `TextureWrap::Repeat` (`Shooter/ShooterLevel.cpp`, lines 14-35). Offsets advance using delta time and wrap with `std::fmod`: far offset within two logical heights, near offset within one. Mirrored repeat hides a vertical edge mismatch in the far bitmap; the near tile repeats normally.

`ResourceManager::make_star_layer` composes a 640 by 480 RGBA CPU buffer from three 8-by-2 sheets of 4-by-4 dust sprites. It uses a fixed `std::mt19937` seed (`0x5EED`), chooses 260 sprites, scales each by 1-3, and wraps each destination pixel modulo the tile dimensions so sprites crossing an edge continue at the opposite edge. The finished buffer uploads as a `Texture` and is cached in memory; no generated image asset is checked in. The selected speeds, sheet layout, and tile size are fixed in the current code rather than exposed as user settings.

## 4. Testing and quality

| Check | Evidence and limitation |
|---|---|
| MSVC AddressSanitizer | The clean ASan preset build completed with 0 warnings and 0 errors; a 2-second automatic smoke run exited 0 without an ASan diagnostic. Earlier 12-second and 62-second smoke runs also exited normally, with the longer run exercising automatic enemy, projectile, and explosion activity. No input was injected: interactive ASan gameplay (firing, death and respawn) is not yet done. |
| Debug CRT leak report | `_CRTDBG_LEAK_CHECK_DF` is enabled in the MSVC Debug `main`; the 2-second Debug smoke run exited 0 without a CRT leak report. A prior 12-second Debug smoke run also produced no report. |
| `/W4` warnings | The root CMake file applies `/W4` to both targets. Fresh Debug, Release and ASan preset builds completed with 0 warnings and 0 errors. |
| Engine header boundary | A temporary SDL include in a Shooter `.cpp` produced the expected MSVC C1083 missing-header error and was removed. Public engine headers were searched for SDL, OpenGL/GLAD, Box2D, and GLM includes; none were found. |
| Shader diagnostics | Source throws with filename and compiler/linker info log. A broken-fragment test was performed in the prior session, but its exact driver-specific log is not retained here, so no exact log text is reproduced. |
| CI | The first GitHub Actions run failed in both jobs: Windows because the preset hard-coded `Visual Studio 17 2022`, and Ubuntu because `autoconf-archive` was missing. The fix removes the fixed generator and architecture from the default preset so CMake selects the runner's default Windows generator, and adds `autoconf-archive` to Ubuntu's apt packages. CI result after fix: TO BE FILLED |
| Clean clone | Not yet done. Configure/build/run from a fresh local clone following only the README remains an outstanding check; do not describe it as passed. |
| Gamepad and hot-plug | A physical controller was tested: movement and firing with the South button work. Hot-plug (connecting or removing a controller while the game runs) is not tested. |

The ASan build is for testing only, not submission. The MSVC runtime DLL copy is wired as a post-build step for `Shooter`. Interactive ASan gameplay, including firing, ship death and respawn, is not yet done. The available smoke evidence covers startup, automatic spawns and process cleanup, not every interactive gameplay path. There is no automated test target in the current CMake files.

## 5. References

Only sources relevant to this implementation are listed. No outside books or pattern catalogs are added.

1. Gustavo Reis, *Your own 2D Game Engine*, course document supplied with the project.
2. Gustavo Reis, *Toolchain: CMake, vcpkg and an Engine-Owned Entry Point*, course document supplied with the project.
3. SDL Wiki, SDL3 API documentation: <https://wiki.libsdl.org/SDL3/QuickReference> and `SDL_GetBasePath`: <https://wiki.libsdl.org/SDL3/SDL_GetBasePath>.
4. Box2D, *Box2D Documentation*: <https://box2d.org/documentation/index>.
5. Microsoft, vcpkg manifest mode: <https://learn.microsoft.com/en-us/vcpkg/users/manifests>.
6. CMake, `cmake-presets(7)`: <https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html>.
7. Khronos Group, *The OpenGL Shading Language, Version 3.30*: <https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.3.30.pdf>; Khronos OpenGL registry: <https://registry.khronos.org/OpenGL/index_gl.php>.
8. Unity Manual, *Managing update and execution order*: <https://docs.unity3d.com/Manual/managing-update-order.html>. Used only as a general loop-order reference; this project is not built with Unity.
9. Microsoft Learn, *AddressSanitizer*: <https://learn.microsoft.com/en-us/cpp/sanitizers/asan?view=msvc-170>; *AddressSanitizer runtime*: <https://learn.microsoft.com/en-us/cpp/sanitizers/asan-runtime?view=msvc-170>.

## 6. Objectives achieved and not achieved

The percentages below are copied from Gustavo Reis's *Your own 2D Game Engine*, pages 5-6 (the shared project brief includes both the ATGP and CG tables). Status describes implementation in the current source, not a guaranteed grade.

### ATGP objectives achieved

- **RAII wrapper classes (10%):** SDL window/context, GL context, shader program, texture, GLRenderer's VAO/VBO handles, Box2D world/bodies, gamepads and actor ownership are managed by destructors or smart pointers. The GL object handles also clean up during constructor unwinding.
- **Renderer abstraction (10%):** public game-facing Renderer and private OpenGL implementation; gameplay calls no SDL or OpenGL renderer directly.
- **Game loop (15%):** input polling, fixed-step accumulator and distinct update/render passes.
- **Input abstraction (10%):** named keyboard/gamepad actions and axes; physical-controller movement and South-button fire were tested. Hot-plug handlers are implemented but hot-plug itself is untested.
- **Resource manager (10%):** executable-relative path resolution, texture/shader caches and generated star tile cache; runtime cache assertion.
- **Level / Actor ownership (15%):** Level owns actors by `unique_ptr` and applies spawn/destroy queues at a safe point.
- **Animation system (10%):** timed looping and one-shot clips, ship direction clips and explosion one-shot.
- **Box2D collisions (10%):** v3 world/body/sensor events, pixel conversion, masks and overlap-only gameplay collision handling.
- **Report (10%):** this document is the report source and deliverable PDF.

### ATGP objectives not achieved or weak

- **Input abstraction (10%) - test gap:** hot-plug handlers exist, but connecting or removing a physical controller while the game runs has not been tested.
- **Resource manager (10%) - test gap:** cache reuse is asserted/logged, but there is no standalone automated cache or leak test target.
- **Report / toolchain acceptance risk:** a README-only configure/build/run from a fresh clone has not been done. The course brief says a project that does not build from a clean clone following README instructions will not be evaluated; this is the highest-priority unresolved check.
- **CI validation:** the first hosted run failed in both jobs; fixes are applied, but the post-fix run result is pending. See the Testing table's `CI result after fix: TO BE FILLED` placeholder.
- **Interactive ASan coverage:** not yet done; firing, losing all health and respawning have not been exercised under ASan.
- **Gameplay feedback:** ship health is internal only; there is no HUD, score, sound, game-over state or menu. Score/game-over/menus are deliberate scope decisions; no sound and no HUD are omissions.
- **Configuration quality:** logical dimensions are not represented by a separate logical-resolution type. Width/height are passed from `ShooterGame`, repeated as parallax dimensions, and assumed by the generated star texture and some game constants. Changing resolution requires coordinated edits.
- **Code maintainability:** some gameplay actor implementations are compressed into long single-line function definitions, which makes review and live modification harder.

### CG objectives achieved

- **OpenGL context and setup (10%):** SDL-created 3.3 core context, GLAD loader, VAO/VBO quad, viewport resize and alpha blending.
- **Shader programs (15%):** GLSL 3.30 vertex/fragment pair, projection/model/UV uniforms, compile/link status and info-log errors.
- **Texture loading, transparency and blending (15%):** BMP to RGBA upload, CPU magenta-to-transparent conversion, nearest sampling and alpha blending.
- **Sprite-sheet frames via UV coordinates (15%):** validated row-major frame selection, half-texel insets and texture-dimension checks.
- **Transformations (25%):** center pivot, translate * rotate * scale model matrix, top-left orthographic projection and projectile rotation.
- **Parallax background (10%):** slow mirrored far bitmap, faster alpha star tile generated in memory, delta-time scroll with wrapped offsets.
- **Report (10%):** rendering pipeline, shader source, matrix, UV formula and layer choices are documented above.

### CG objectives not achieved or weak

- **Parallax background (10%) - test gap:** no image-based automated test covers sprite orientation, alpha fringe, frame seams, resized-window appearance, or parallax seams. Manual visual checks are not a reproducible automated test.
- **Shader programs (15%) - evidence gap:** source includes filename and GL compiler/linker info logs, and a broken-shader test was done, but the exact driver-specific error text was not retained with this deliverable.
- **OpenGL setup, texture, UV and transformations:** implemented; no automated visual regression test or scene capture test is included.
- There is no mipmapping, batching, lighting, post-processing, or shader tint/color control. These are outside the current simple sprite pipeline.
- The background tile and layer speeds are hard-coded; no runtime tuning interface is provided.

