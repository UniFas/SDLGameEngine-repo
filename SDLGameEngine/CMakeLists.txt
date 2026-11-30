add_library(SDLGameEngine STATIC
    include/engine/Engine.h
    include/engine/EngineConfig.h
    include/engine/Game.h
    include/engine/Level.h
    src/Engine.cpp
    src/EntryPoint.cpp
    src/GLContext.cpp
    src/GLContext.h
    src/SdlContext.cpp
    src/SdlContext.h
    src/Window.cpp
    src/Window.h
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
