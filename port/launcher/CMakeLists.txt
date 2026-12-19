# The handheld launcher: a small SDL program the PortMaster script runs before the game.
add_executable(OpenTSLauncher launcher.cpp)
target_compile_features(OpenTSLauncher PRIVATE cxx_std_20)
target_link_libraries(OpenTSLauncher PRIVATE SDL3::SDL3-static)
target_link_options(OpenTSLauncher PRIVATE -static-libstdc++ -static-libgcc)
set_target_properties(OpenTSLauncher PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    OUTPUT_NAME "OpenTSLauncher"
)
