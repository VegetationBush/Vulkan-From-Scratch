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

#ifdef NDEBUG
    constexpr bool enableValidationLayers = false;
#else
    constexpr bool enableValidationLayers = true;
#endif

/*
    vk::DebugUtilsMessageSeverityFlagBitsEXT::eVerbose:
    Diagnostic message from Vulkan components like the loader, layers and drivers

    vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo:
    Informational message like the creation of a resource

    vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning:
    Message about behavior that is not necessarily an error, but very likely a bug
    in your application

    vk::DebugUtilsMessageSeverityFlagBitsEXT::eError:
    Message about behavior that is invalid and may cause crashes

    Severity is enumerated such that higher a higher severity value implies higher
    severity

    ---

    vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral:
    Some event has happened that is unrelated to the specification or performance

    vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation:
    Something has happened that violates the specification or indicates a possible
    mistake

    vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance:
    Potential non-optimal use of Vulkan

    ---

    vk::DebugUtilsMessengerCallbackDataEXT is a struct with:
    pMessage:    The debug message as a null-terminated string
    pObjects:    Array of Vulkan object handles related to the message
    objectCount: Number of objects in the array
*/
static VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(
    vk::DebugUtilsMessageSeverityFlagBitsEXT severity,
    vk::DebugUtilsMessageTypeFlagsEXT type,
    const vk::DebugUtilsMessengerCallbackDataEXT *pCallbackData,
    void *pUserData
) {
    if ( // only run if it's a warning or error
        severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning ||
        severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eError
    ) {
        std::cerr << "validation layer: type " << to_string(type) << " msg: " << pCallbackData->pMessage << std::endl;
    }
    
    return vk::False;
}

class HelloTriangleApplication
{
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
    vk::raii::Context context;
    vk::raii::Instance instance = nullptr;
    vk::raii::DebugUtilsMessengerEXT debugMessenger = nullptr;

    /*
        Instance extensions are optional features that extend the Vulkan API at
        the instance level. Essentially, they let you enable functionality in
        various places.
    */
    std::vector<const char*> getRequiredInstanceExtensions() {
        uint32_t glfwExtensionCount = 0;
        auto glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

        /*
            Range Constructor
            Constructs a vector from a range of iterators [first, last).
            
            std::vector<int> v(arr, arr + n);

            Explanation:
            GlfwExtensions is a `const char**` ("array" of `const char*`), pointing to
            the first element (e.g., memory location 0).

            The array ends at memory location `glfwExtensions + glfwExtensionCount`
            (e.g., 0 + glfwExtensionCount).
        */
        std::vector extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);

        if (enableValidationLayers) {
            /*
                "push_back" appends to the end of the array
                vk::EXTDebugUtilsExtensionName is just a macro that expands to
                "VK_EXT_debug_utils", preventing spelling errors
            */ 
            extensions.push_back(vk::EXTDebugUtilsExtensionName);
        }

        return extensions;
    }

    void createInstance() {
        constexpr vk::ApplicationInfo appInfo{
            .pApplicationName = "Hello Triangle",
            .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
            .pEngineName = "No Engine",
            .engineVersion = VK_MAKE_VERSION(1, 0, 0),
            .apiVersion = vk::ApiVersion14
        };

        // Get the required extensions.
        auto requiredExtensions = getRequiredInstanceExtensions();

        // Check if the required extensions are supported by the Vulkan implementation.
        auto extensionProperties = context.enumerateInstanceExtensionProperties();
        auto unsupportedPropertyIt =
            std::ranges::find_if(
                requiredExtensions,
                [&extensionProperties](auto const &requiredExtension) {
                    return std::ranges::none_of(
                        extensionProperties,
                        [requiredExtension](auto const &extensionProperty) {
                            return strcmp(extensionProperty.extensionName, requiredExtension) == 0;
                        }
                    );
                }
            );
        if (unsupportedPropertyIt != requiredExtensions.end())
        {
            throw std::runtime_error("Required extension not supported: " + std::string(*unsupportedPropertyIt));
        }

        const std::vector<char const*> validationLayers = {
            "VK_LAYER_KHRONOS_validation"
        };

        // Get the required layers
        std::vector<char const*> requiredLayers;
        if (enableValidationLayers)
        {
            requiredLayers.assign(validationLayers.begin(), validationLayers.end());
        }

        // Check if the required layers are supported by the Vulkan implementation.
        auto layerProperties = context.enumerateInstanceLayerProperties();
        auto unsupportedLayerIt = std::ranges::find_if( // returns any required layer that is unsupported
            requiredLayers,
            [&layerProperties](auto const &requiredLayer) {
                return std::ranges::none_of( // to check if unsupported, none of the layers match the required layer
                    layerProperties,
                    [&requiredLayer](auto const &layerProperty) {
                        return strcmp(layerProperty.layerName, requiredLayer) == 0;
                    }
                );
            }
        );
        if (unsupportedLayerIt != requiredLayers.end())
        {
            throw std::runtime_error("Required layer not supported: " + std::string(*unsupportedLayerIt));
        }

        vk::InstanceCreateInfo createInfo{
            .pApplicationInfo = &appInfo,
            .enabledLayerCount = static_cast<uint32_t>(requiredLayers.size()),
            .ppEnabledLayerNames = requiredLayers.data(),
            .enabledExtensionCount = static_cast<uint32_t>(requiredExtensions.size()),
            .ppEnabledExtensionNames = requiredExtensions.data(),
        };

        instance = vk::raii::Instance(context, createInfo);
    }

    void initVulkan() {
        createInstance();
        setupDebugMessenger();
    }

    void setupDebugMessenger() {
        if (!enableValidationLayers) return;
        
        // specifies all the severities the callback should be called for
        vk::DebugUtilsMessageSeverityFlagsEXT severityFlags(
            vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
            vk::DebugUtilsMessageSeverityFlagBitsEXT::eError
        );

        // specifies all the message types the callback should be called for
        vk::DebugUtilsMessageTypeFlagsEXT messageTypeFlags(
            vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral |
            vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance | 
            vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation
        );


        vk::DebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfoEXT{
            .messageSeverity = severityFlags,
            .messageType = messageTypeFlags,
            .pfnUserCallback = &debugCallback
        };
    }

    void mainLoop() {

        // keep the application running until either an error occurs or the window is closed
        while (!glfwWindowShouldClose(window))
        {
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

int main() {
    try {
        HelloTriangleApplication app;
        app.run();
    }
    catch (const std::exception &e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}