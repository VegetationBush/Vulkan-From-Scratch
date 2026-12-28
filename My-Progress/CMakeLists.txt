cmake_minimum_required(VERSION 3.23)

project(HelloTriangleApplication LANGUAGES CXX)

add_executable(app src/HelloTriangleApplication.cpp)
target_compile_features(app PRIVATE cxx_std_20)

# vcpkg can find these packages for us
find_package(Vulkan REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(Stb REQUIRED)
find_package(tinyobjloader CONFIG REQUIRED)

target_link_libraries(app PRIVATE
    Vulkan::Vulkan
    glfw
    glm::glm
    tinyobjloader::tinyobjloader
)

find_path(STB_INCLUDE_DIRS "stb_image.h" REQUIRED)
target_include_directories(app PRIVATE
    "${STB_INCLUDE_DIRS}"
)

# Slang shader compilation

# find the slangc compiler executable (also hardcoded... 😭)
find_program(SLANGC_EXECUTABLE
    NAMES slangc
    PATHS "C:/VulkanSDK/1.4.363.1/Bin"
    REQUIRED
)

set(SHADER_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/shader.slang")
set(SHADER_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/shaders")
set(SHADER_OUTPUT "${SHADER_OUTPUT_DIR}/shader.spv")

add_custom_command(
    OUTPUT "${SHADER_OUTPUT}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory
            "${SHADER_OUTPUT_DIR}"
    COMMAND "${SLANGC_EXECUTABLE}"
            "${SHADER_SOURCE}"
            -target spirv
            -profile spirv_1_4
            -emit-spirv-directly
            -fvk-use-entrypoint-name
            -entry vertMain
            -entry fragMain
            -o "${SHADER_OUTPUT}"
    DEPENDS "${SHADER_SOURCE}"
    VERBATIM # tells the command to pass exactly as written
    COMMENT "Compiling Slang shaders"
)

add_custom_target(compile_shaders DEPENDS "${SHADER_OUTPUT}")
add_dependencies(app compile_shaders)

target_compile_definitions(app PRIVATE SHADER_PATH="${SHADER_OUTPUT}")

add_custom_command(TARGET app POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${SHADER_OUTPUT}"
            "$<TARGET_FILE_DIR:app>/shader.spv"
    VERBATIM
)

# copy the assets folder into the build directory
add_custom_command(TARGET app POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/src/assets"
        "$<TARGET_FILE_DIR:app>/assets"
    COMMENT
)

# Optionally disable optimization in Debug builds (faster testing!)
option(DEBUG_OPTIMIZATIONS "Enable optimizations in Debug builds" OFF)
if(MSVC)
    target_compile_options(app PRIVATE
        $<$<CONFIG:Debug>:$<$<BOOL:${DEBUG_OPTIMIZATIONS}>:/O2>>
        $<$<CONFIG:Debug>:$<$<NOT:$<BOOL:${DEBUG_OPTIMIZATIONS}>>:/Od>>
    )
else()
    target_compile_options(app PRIVATE
        $<$<CONFIG:Debug>:$<$<BOOL:${DEBUG_OPTIMIZATIONS}>:-O2>>
        $<$<CONFIG:Debug>:$<$<NOT:$<BOOL:${DEBUG_OPTIMIZATIONS}>>:-O0>>
    )
endif()