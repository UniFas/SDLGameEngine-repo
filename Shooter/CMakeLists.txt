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
add_custom_command(TARGET Shooter POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:Shooter>/assets"
    VERBATIM
)

set_target_properties(Shooter PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:Shooter>"
)
