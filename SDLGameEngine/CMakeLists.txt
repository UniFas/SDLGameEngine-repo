add_library(SDLGameEngine STATIC
    include/engine/Actor.h
    include/engine/Animation.h
    include/engine/Animator.h
    include/engine/Engine.h
    include/engine/EngineConfig.h
    include/engine/Game.h
    include/engine/InputManager.h
    include/engine/Level.h
    include/engine/PhysicsWorld.h
    include/engine/Renderer.h
    src/Engine.cpp
    src/EntryPoint.cpp
    src/Animation.cpp
    src/Animator.cpp
    src/GLRenderer.cpp
    src/GLRenderer.h
    src/GLHandles.cpp
    src/GLHandles.h
    src/GLContext.cpp
    src/GLContext.h
    src/Level.cpp
    src/PhysicsWorld.cpp
    src/InputManager.cpp
    src/ResourceManager.cpp
    src/ResourceManager.h
    src/SdlContext.cpp
    src/SdlContext.h
    src/Shader.cpp
    src/Shader.h
    src/Texture.cpp
    src/Texture.h
    src/Window.cpp
    src/Window.h
    shaders/sprite.vert
    shaders/sprite.frag
)

target_include_directories(SDLGameEngine
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(SDLGameEngine PRIVATE SDL3::SDL3 box2d::box2d glad::glad glm::glm)
enable_warnings(SDLGameEngine)

set(ENGINE_SHADER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/shaders" CACHE INTERNAL "Engine shader directory")

function(engine_add_runtime_files target)
    if(EXISTS "${ENGINE_SHADER_DIR}")
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${ENGINE_SHADER_DIR}"
                "$<TARGET_FILE_DIR:${target}>/shaders"
            VERBATIM
        )
    endif()
endfunction()
