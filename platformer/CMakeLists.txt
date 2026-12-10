add_executable(${PROJECT_NAME}
    main.cpp
    Game.h
    GameComponents.h
    Assets.h Assets.cpp
    Level.h Level.cpp
    GameSystems.h GameSystems.cpp
    Scenes.h Scenes.cpp
)

target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_SOURCE_DIR}/engine)
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_20)
target_link_libraries(${PROJECT_NAME} PRIVATE ECS)
add_dependencies(${PROJECT_NAME} copy_assets)
enable_warnings(${PROJECT_NAME})
