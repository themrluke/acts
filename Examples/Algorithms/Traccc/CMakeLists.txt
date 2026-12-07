acts_add_library(ExamplesTraccc src/TracccTruthFitAlgorithm.cpp)
target_include_directories(
    ActsExamplesTraccc
    PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_link_libraries(
    ActsExamplesTraccc
    PUBLIC Acts::ExamplesFramework Acts::PluginDetray
)

acts_compile_headers(ExamplesTraccc GLOB "include/**/*.hpp")
