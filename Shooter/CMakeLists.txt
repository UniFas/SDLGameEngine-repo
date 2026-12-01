add_executable(Shooter
    GameActors.cpp
    GameActors.h
    Missile.cpp
    Missile.h
    PlayerShip.cpp
    PlayerShip.h
    ShooterGame.cpp
    ShooterLevel.cpp
    ShooterLevel.h
)
target_link_libraries(Shooter PRIVATE SDLGameEngine)
enable_warnings(Shooter)

engine_add_runtime_files(Shooter)
if(MSVC AND ENGINE_ENABLE_ASAN)
    get_filename_component(MSVC_COMPILER_DIRECTORY "${CMAKE_CXX_COMPILER}" DIRECTORY)
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(MSVC_ASAN_ARCH "x86_64")
    else()
        set(MSVC_ASAN_ARCH "i386")
    endif()
    set(MSVC_ASAN_RUNTIME "${MSVC_COMPILER_DIRECTORY}/clang_rt.asan_dynamic-${MSVC_ASAN_ARCH}.dll")
    if(NOT EXISTS "${MSVC_ASAN_RUNTIME}")
        message(FATAL_ERROR "MSVC AddressSanitizer runtime DLL not found: ${MSVC_ASAN_RUNTIME}")
    endif()
    add_custom_command(TARGET Shooter POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${MSVC_ASAN_RUNTIME}"
            "$<TARGET_FILE_DIR:Shooter>"
        VERBATIM
    )
endif()
add_custom_command(TARGET Shooter POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:Shooter>/assets"
    VERBATIM
)

set_target_properties(Shooter PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:Shooter>"
)
