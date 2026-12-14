#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS

#if defined(__INTELLISENSE__) || !defined(USE_CPP20_MODULES)
    #include <vulkan/vulkan_raii.hpp>
#else
    import vulkan_hpp;
#endif

#include <iostream>
#include <stdexcept>
#include <cstdlib>
#include "gflw_guard.hpp"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

class HelloTriangleApplication {
public:
    void run() {
        initWindow();
        initVulkan();
        mainLoop();
        cleanup();
    }

private:
    GlfwGuard glfwGuard;
    GLFWwindow *window = nullptr;

    void initVulkan() {

    }

    void mainLoop() {

        // keep the application running until either an error occurs or the window is closed
        while (!glfwWindowShouldClose(window)) {
            glfwPollEvents();
        }
    }

    void cleanup() {

    }
    void initWindow() {
        // GLFW was originally designed to create an OpenGL context, tell it not to with a window hint
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

        // Window resizing needs special handling; disable now for simplicity
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

        constexpr uint32_t WIDTH = 800;
        constexpr uint32_t HEIGHT = 600;
        window = glfwCreateWindow(WIDTH, HEIGHT, "Vulkan", nullptr, nullptr);
    }
};

int main()
{
    try
    {
        HelloTriangleApplication app;
        app.run();
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}