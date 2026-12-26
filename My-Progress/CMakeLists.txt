# I have NO IDEA how to use cmake
# I tried making the paths to directories and libraries more dynamic, but that was too hard
# So... they're hardcoded instead

cmake_minimum_required(VERSION 3.23)

project(HelloTriangleApplication LANGUAGES CXX)

add_executable(app src/HelloTriangleApplication.cpp)
target_compile_features(app PRIVATE cxx_std_20)

# hardcoded 😔
target_include_directories(app PRIVATE
    "C:/VulkanSDK/1.4.363.1/Include"
    "C:/Libraries/glfw-3.5.1.bin.WIN64/include"
    "C:/Libraries/glm"
    "C:/Libraries/stb"
)
target_link_libraries(app PRIVATE
    "C:/VulkanSDK/1.4.363.1/Lib/vulkan-1.lib"
    "C:/Libraries/glfw-3.5.1.bin.WIN64/lib-vc2022/glfw3.lib"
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