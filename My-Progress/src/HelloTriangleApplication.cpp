#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#define VK_USE_PLATFORM_WIN32_KHR

#if defined(__INTELLISENSE__) || !defined(USE_CPP20_MODULES)
#	include <vulkan/vulkan_raii.hpp>
#else
import vulkan_hpp;
#endif

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#define GLFW_EXPOSE_NATIVE_WIN32        // tells GLFW's native header to expose its
                                        // Win32-specific API
#include "gflw_guard.hpp"
#include <GLFW/glfw3native.h>

#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/hash.hpp>

#define GLM_FORCE_DEPTH_ZERO_TO_ONE        // without this macro, the perspective projection matrix uses [-1, 1]; with
                                           // the macro, glm uses [0, 1]
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>

#ifdef NDEBUG
constexpr bool enableValidationLayers = false;
#else
constexpr bool enableValidationLayers = true;
#endif

#undef max        // something is defining max as a macro; undefine the macro

/*
    vk::DebugUtilsMessageSeverityFlagBitsEXT::eVerbose:
    Diagnostic message from Vulkan components like the loader, layers and
   drivers

    vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo:
    Informational message like the creation of a resource

    vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning:
    Message about behavior that is not necessarily an error, but very likely a
   bug in your application

    vk::DebugUtilsMessageSeverityFlagBitsEXT::eError:
    Message about behavior that is invalid and may cause crashes

    Severity is enumerated such that higher a higher severity value implies
   higher severity

    ---

    vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral:
    Some event has happened that is unrelated to the specification or
   performance

    vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation:
    Something has happened that violates the specification or indicates a
   possible mistake

    vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance:
    Potential non-optimal use of Vulkan

    ---

    vk::DebugUtilsMessengerCallbackDataEXT is a struct with:
    pMessage:    The debug message as a null-terminated string
    pObjects:    Array of Vulkan object handles related to the message
    objectCount: Number of objects in the array
*/
static VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(
    vk::DebugUtilsMessageSeverityFlagBitsEXT      severity,
    vk::DebugUtilsMessageTypeFlagsEXT             type,
    const vk::DebugUtilsMessengerCallbackDataEXT *pCallbackData,
    void                                         *pUserData
) {
	if (        // only run if it's a warning or error
	    severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning ||
	    severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eError
	) {
		std::cerr << "validation layer: type " << to_string(type) << " msg: " << pCallbackData->pMessage << std::endl;
	}

	return vk::False;
}

// the device should have a swapchain extension to be capable of presenting
// images directly to the screen
static const std::vector<const char *> requiredDeviceExtension = {vk::KHRSwapchainExtensionName};

struct Vertex {
	glm::vec3 pos;
	glm::vec3 color;
	glm::vec2 texCoord;

	static vk::VertexInputBindingDescription getBindingDescription() {
		return {.binding = 0, .stride = sizeof(Vertex), .inputRate = vk::VertexInputRate::eVertex};
	}
	static std::array<vk::VertexInputAttributeDescription, 3> getAttributeDescriptions() {
		return {
		    {{.location = 0, .binding = 0, .format = vk::Format::eR32G32B32Sfloat, .offset = offsetof(Vertex, pos)},
			 {.location = 1, .binding = 0, .format = vk::Format::eR32G32B32Sfloat, .offset = offsetof(Vertex, color)},
			 {.location = 2, .binding = 0, .format = vk::Format::eR32G32Sfloat, .offset = offsetof(Vertex, texCoord)}}
		};
	}

	bool operator==(const Vertex &other) const {
		return pos == other.pos && color == other.color && texCoord == other.texCoord;
	}
};

template <>
struct std::hash<Vertex> {
	size_t operator()(Vertex const &vertex) const {
		return ((std::hash<glm::vec3>()(vertex.pos) ^ (std::hash<glm::vec3>()(vertex.color) << 1)) >> 1) ^
		       (std::hash<glm::vec2>()(vertex.texCoord) << 1);
	}
};

struct UniformBufferObject {
	alignas(16) glm::mat4 model;
	alignas(16) glm::mat4 view;
	alignas(16) glm::mat4 proj;
};

constexpr uint32_t WIDTH        = 800;
constexpr uint32_t HEIGHT       = 600;
const std::string  MODEL_PATH   = "assets/viking_room.obj";
const std::string  TEXTURE_PATH = "assets/viking_room.png";

static std::vector<char> readFile(const std::string &filename) {
	const auto path = std::filesystem::absolute(filename);

	std::ifstream file(filename, std::ios::ate | std::ios::binary);

	if (!file.is_open()) {
		throw std::runtime_error("failed to open file!");
	}

	std::vector<char> buffer(file.tellg());
	file.seekg(0, std::ios::beg);
	file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));

	file.close();

	return buffer;
}

/*
    Instance extensions are optional features that extend the Vulkan API at
    the instance level. Essentially, they let you enable functionality in
    various places.
*/
std::vector<const char *> getRequiredInstanceExtensions() {
	uint32_t glfwExtensionCount = 0;
	auto     glfwExtensions     = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

	/*
	    Range Constructor
	    Constructs a vector from a range of iterators [first, last).

	    std::vector<int> v(arr, arr + n);

	    Explanation:
	    GlfwExtensions is a `const char**` ("array" of `const char*`), pointing
	   to the first element (e.g., memory location 0).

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

constexpr int MAX_FRAMES_IN_FLIGHT = 2;

class HelloTriangleApplication {
  public:
	void run() {
		initWindow();
		initVulkan();
		mainLoop();
		cleanup();
	}

  private:
	GlfwGuard          glfwGuard;                 // Ensures the gflw initialization works
	GLFWwindow        *window = nullptr;          // Window the surface writes to
	vk::raii::Context  context;                   // Loads the Vulkan library and dispatches global
	                                              // (pre-instance) functions
	vk::raii::Instance instance = nullptr;        // Connection between the app and Vulkan; created after context
	vk::raii::DebugUtilsMessengerEXT debugMessenger = nullptr;        // Receives validation-layer messages (errors,
	                                                                  // warnings) via a callback
	vk::raii::PhysicalDevice         physicalDevice = nullptr;        // Handle to the selected GPU (queried for
	                                                                  // properties/features/queues)
	vk::raii::Device                 device         = nullptr;        // Logical device: the main interface for
	                                                                  // creating GPU resources
	vk::raii::Queue                  queue   = nullptr;        // Queue used to submit graphics/draw command buffers
	vk::raii::SurfaceKHR             surface = nullptr;        // Abstract window surface to present rendered images to
	vk::raii::Pipeline               graphicsPipeline = nullptr;        // The graphics pipeline
	uint32_t                         queueIndex       = ~0;

	vk::raii::CommandPool                commandPool = nullptr;
	std::vector<vk::raii::CommandBuffer> commandBuffers;

	std::vector<Vertex>    vertices;
	std::vector<uint32_t>  indices;
	vk::raii::Buffer       vertexBuffer       = nullptr;
	vk::raii::DeviceMemory vertexBufferMemory = nullptr;
	vk::raii::Buffer       indexBuffer        = nullptr;
	vk::raii::DeviceMemory indexBufferMemory  = nullptr;

	uint32_t               mipLevels          = 0;
	vk::raii::Image        textureImage       = nullptr;
	vk::raii::DeviceMemory textureImageMemory = nullptr;
	vk::raii::ImageView    textureImageView   = nullptr;
	vk::raii::Sampler      textureSampler     = nullptr;

	vk::raii::Image        depthImage       = nullptr;
	vk::raii::DeviceMemory depthImageMemory = nullptr;
	vk::raii::ImageView    depthImageView   = nullptr;

	/*
	    Descriptor pools allocate descriptor sets defined by a descriptor set layout.

	    Essentially, a descriptor pool is a "bucket", a descriptor set layout is an
	    ordered string of empty "shapes" in the bucket, and the descriptor set is a
	    collection of descriptors that fill in one one of the string of "shapes" one
	    -to-one. Every "shape" has a unique binding number, which can be referenced
	    in Slang as:
	    [[vk::binding(binding, set)]]

	    For example, '[[vk::binding(1, 3)]]' is referencing set '3' with binding '1'.

	    Multiple descriptor sets are specified in 'pipelineLayout' in '.pSetLayouts',
	    of which would be referenced in the shader by index.
	 */
	vk::raii::DescriptorSetLayout        descriptorSetLayout = nullptr;
	vk::raii::DescriptorPool             descriptorPool      = nullptr;
	std::vector<vk::raii::DescriptorSet> descriptorSets;
	vk::raii::PipelineLayout             pipelineLayout =
	    nullptr;        // Describes descriptor sets and push constants (which is small data that can be sent directly
		                // to the shader without using descriptor sets) used by the pipeline

	std::vector<vk::raii::Buffer>       uniformBuffers;
	std::vector<vk::raii::DeviceMemory> uniformBuffersMemory;
	std::vector<void *>                 uniformBuffersMapped;        // mapped memory from "uniformBuffersMemory"

	bool     framebufferResized = false;        // explicit flag that triggers swapchain resizing
	uint32_t frameIndex         = 0;

	vk::raii::SwapchainKHR swapChain = nullptr;           // Chain of images that are rendered to and presented to the
	                                                      // surface
	std::vector<vk::Image> swapChainImages;               // Raw images owned by the swapchain
	                                                      // (not destroyed manually)
	vk::SurfaceFormatKHR   swapChainSurfaceFormat;        // Chosen pixel format + color space for the
	                                                      // swapchain images
	vk::Extent2D           swapChainExtent;               // Resolution (width/height) of the swapchain images
	std::vector<vk::raii::ImageView> swapChainImageViews;        // Views describing how to access each swapchain
	                                                             // image (one per image)

	std::vector<vk::raii::Semaphore> presentCompleteSemaphores;
	std::vector<vk::raii::Semaphore> renderFinishedSemaphores;
	std::vector<vk::raii::Fence>     inFlightFences;

	void createInstance() {
		constexpr vk::ApplicationInfo appInfo{
		    .pApplicationName   = "Hello Triangle",
		    .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
		    .pEngineName        = "No Engine",
		    .engineVersion      = VK_MAKE_VERSION(1, 0, 0),
		    .apiVersion         = vk::ApiVersion14
		};

		// Get the required extensions.
		auto requiredExtensions = getRequiredInstanceExtensions();

		// Check if the required extensions are supported by the Vulkan
		// implementation.
		auto extensionProperties = context.enumerateInstanceExtensionProperties();
		auto unsupportedPropertyIt =
		    std::ranges::find_if(requiredExtensions, [&extensionProperties](auto const &requiredExtension) {
			    return std::ranges::none_of(extensionProperties, [requiredExtension](auto const &extensionProperty) {
				    return strcmp(extensionProperty.extensionName, requiredExtension) == 0;
			    });
		    });

		// unsupportedPropertyIt will equal to requiredExtensions.end() if
		// nothing is found since it exhausted all options
		if (unsupportedPropertyIt != requiredExtensions.end()) {
			throw std::runtime_error("Required extension not supported: " + std::string(*unsupportedPropertyIt));
		}

		const std::vector<char const *> validationLayers = {
		    "VK_LAYER_KHRONOS_validation"        // checks API misuse, invalid
			                                     // parameters, synchronization errors,
			                                     // resource lifetime issues, and more.
		};

		// Get the required layers
		std::vector<char const *> requiredLayers;
		if (enableValidationLayers) {
			requiredLayers.assign(validationLayers.begin(), validationLayers.end());
		}

		// Check if the required layers are supported by the Vulkan
		// implementation.
		auto layerProperties = context.enumerateInstanceLayerProperties();
		auto unsupportedLayerIt = std::ranges::find_if(        // returns any required
		                                                       // layer that is unsupported
		    requiredLayers,
		    [&layerProperties](auto const &requiredLayer) {
			    return std::ranges::none_of(        // to check if unsupported, none of the
				                                    // layers match the required layer
			        layerProperties,
			        [&requiredLayer](
			            auto const &layerProperty) { return strcmp(layerProperty.layerName, requiredLayer) == 0; });
		    });
		if (unsupportedLayerIt != requiredLayers.end()) {
			throw std::runtime_error("Required layer not supported: " + std::string(*unsupportedLayerIt));
		}

		vk::InstanceCreateInfo createInfo{
		    .pApplicationInfo        = &appInfo,        // application info
		    .enabledLayerCount       = static_cast<uint32_t>(requiredLayers.size()),
		    .ppEnabledLayerNames     = requiredLayers.data(),
		    .enabledExtensionCount   = static_cast<uint32_t>(requiredExtensions.size()),
		    .ppEnabledExtensionNames = requiredExtensions.data(),
		};

		instance = vk::raii::Instance(context, createInfo);
	}

	void createSurface() {
		VkSurfaceKHR rawSurface;

		/*
		    Vulkan-Hpp has to bridge two different designs: Vulkan's C API and
		    C++ RAII ownership.

		    GLFW creates a surface using Vulkan's C API, which outputs a raw
		    VkSurfaceKHR. Vulkan-Hpp's RAII wrapper needs to adopt that handle
		    and know which instance to use when destroying it.

		    This is why we first construct `rawSurface`, then pass it into the
		    RAII wrapper so it takes ownership of `rawSurface`, of which it
		    handles resources using RAII.

		    From the tutorial itself:
		    "However, as you see in the above, GLFW only deals with the Vulkan
		    C API. The VkSurfaceKHR object is a C API object. Thankfully, it
		    can natively be promoted to the C++ wrapper, and that’s what we do
		    here."
		*/
		if (glfwCreateWindowSurface(*instance, window, nullptr, &rawSurface) != 0) {
			throw std::runtime_error("failed to create window surface!");
		}
		surface = vk::raii::SurfaceKHR(instance, rawSurface);
	}

	void createLogicalDevice() {
		const std::vector<vk::QueueFamilyProperties> queueFamilyProperties = physicalDevice.getQueueFamilyProperties();

		// get the first index into queueFamilyProperties which supports both
		// graphics and present
		for (uint32_t qfpIndex = 0; qfpIndex < queueFamilyProperties.size(); qfpIndex++) {
			if (
			    // does it support graphics? Implicity supports eTransfer if it does.
			    (queueFamilyProperties[qfpIndex].queueFlags & vk::QueueFlagBits::eGraphics) &&

			    (queueFamilyProperties[qfpIndex].queueFlags & vk::QueueFlagBits::eTransfer) &&

			    // does it support presentation?
			    physicalDevice.getSurfaceSupportKHR(qfpIndex, *surface)
			) {
				queueIndex = qfpIndex;
				break;
			}
		}
		if (queueIndex == ~0) {
			throw std::runtime_error(
			    "Could not find a queue for graphics and present -> "
			    "terminating"
			);
		}

		float                           queuePriority = 0.5f;
		const vk::DeviceQueueCreateInfo deviceQueueCreateInfo{
		    .queueFamilyIndex = queueIndex,
		    .queueCount       = 1,
		    .pQueuePriorities = &queuePriority,
		};

		// Create a chain of feature structures
		vk::StructureChain<
		    vk::PhysicalDeviceFeatures2,
		    vk::PhysicalDeviceVulkan11Features,
		    vk::PhysicalDeviceVulkan13Features,
		    vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT
		>
		    featureChain = {
		        {.features = {.samplerAnisotropy = true}},        // vk::PhysicalDeviceFeatures2 (empty for now)
		        {.shaderDrawParameters = true},                   // Enable shader draw parameters from Vulkan 1.1
		        {.synchronization2 = true, .dynamicRendering = true},        // Enable dynamic rendering from Vulkan 1.3
		        {.extendedDynamicState = true}        // Enable extended dynamic state from the extension
		};

		const vk::DeviceCreateInfo createInfo{
		    .pNext                   = &featureChain.get<vk::PhysicalDeviceFeatures2>(),
		    .queueCreateInfoCount    = 1,
		    .pQueueCreateInfos       = &deviceQueueCreateInfo,
		    .enabledExtensionCount   = static_cast<uint32_t>(requiredDeviceExtension.size()),
		    .ppEnabledExtensionNames = requiredDeviceExtension.data(),
		};
		device = vk::raii::Device(physicalDevice, createInfo);

		queue = vk::raii::Queue(device, queueIndex, 0);
	}

	vk::Extent2D chooseSwapExtent(vk::SurfaceCapabilitiesKHR const &capabilities) {
		/*
		    currentExtent is only set to the special "undefined" value described
		   above when the window manager lets us choose the extent ourselves;
		   any other value means the surface already dictates a fixed extent
		   that we must use as-is.

		    currentExtent is the current width and height of the surface, or the
		   special value (0xFFFFFFFF, 0xFFFFFFFF) indicating that the surface
		   size will be determined by the extent of a swapchain targeting the
		   surface.
		*/
		if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max()) {
			return capabilities.currentExtent;
		}
		int width, height;
		glfwGetFramebufferSize(window, &width, &height);

		return {
		    std::clamp<uint32_t>(width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width),
		    std::clamp<uint32_t>(height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height)
		};
	}

	/*
	    Attempt to choose the best swap present mode available. Ranked:
	    1. Mailbox (Triple Buffering)
	    2. FIFO (Regular VSync)
	*/
	vk::PresentModeKHR chooseSwapPresentMode(std::vector<vk::PresentModeKHR> const &availablePresentModes) {
		// Vulkan specifically says that fifo is guranteed; no reason why
		// checking it was in the tutorial
		assert(std::ranges::any_of(availablePresentModes, [](auto presentMode) {
			return presentMode == vk::PresentModeKHR::eFifo;
		}));
		const auto hasMailbox = std::ranges::any_of(availablePresentModes, [](const vk::PresentModeKHR value) {
			return vk::PresentModeKHR::eMailbox == value;
		});
		return hasMailbox ? vk::PresentModeKHR::eMailbox : vk::PresentModeKHR::eFifo;
	}

	/*
	    Attempts to choose the swapchain format that supports non linear
	   eB8G8R8A8Srgb. Else defaults to a random item in the available formats.
	*/
	vk::SurfaceFormatKHR chooseSwapSurfaceFormat(std::vector<vk::SurfaceFormatKHR> const &availableFormats) {
		assert(!availableFormats.empty());

		const auto formatIt = std::ranges::find_if(availableFormats, [](const auto &format) {
			return format.format == vk::Format::eB8G8R8A8Srgb && format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear;
		});

		/*
		    If `formatIt` is a valid index in the vector, return it.
		    Else, return the first format in the vector as a default.
		*/
		return formatIt != availableFormats.end() ? *formatIt : availableFormats[0];
	}

	uint32_t chooseSwapMinImageCount(vk::SurfaceCapabilitiesKHR const &surfaceCapabilities) {
		auto minImageCount = std::max(3u, surfaceCapabilities.minImageCount);
		if ((0 < surfaceCapabilities.maxImageCount) && (surfaceCapabilities.maxImageCount < minImageCount)) {
			minImageCount = surfaceCapabilities.maxImageCount;
		}
		return minImageCount;
	}

	void createSwapChain() {
		vk::SurfaceCapabilitiesKHR surfaceCapabilities = physicalDevice.getSurfaceCapabilitiesKHR(*surface);
		swapChainExtent                                = chooseSwapExtent(surfaceCapabilities);
		uint32_t minImageCount                         = chooseSwapMinImageCount(surfaceCapabilities);

		std::vector<vk::SurfaceFormatKHR> availableFormats = physicalDevice.getSurfaceFormatsKHR(*surface);
		swapChainSurfaceFormat                             = chooseSwapSurfaceFormat(availableFormats);

		std::vector<vk::PresentModeKHR> availablePresentModes = physicalDevice.getSurfacePresentModesKHR(*surface);

		vk::SwapchainCreateInfoKHR swapChainCreateInfo{
		    .surface          = *surface,
		    .minImageCount    = minImageCount,
		    .imageFormat      = swapChainSurfaceFormat.format,
		    .imageColorSpace  = swapChainSurfaceFormat.colorSpace,
		    .imageExtent      = swapChainExtent,
		    .imageArrayLayers = 1,
		    .imageUsage       = vk::ImageUsageFlagBits::eColorAttachment,
		    .imageSharingMode = vk::SharingMode::eExclusive,
		    .preTransform     = surfaceCapabilities.currentTransform,
		    .compositeAlpha   = vk::CompositeAlphaFlagBitsKHR::eOpaque,
		    .presentMode      = chooseSwapPresentMode(availablePresentModes),
		    .clipped          = true
		};

		swapChain       = vk::raii::SwapchainKHR(device, swapChainCreateInfo);
		swapChainImages = swapChain.getImages();
	}

	vk::raii::ImageView createImageView(const vk::Image &image, vk::Format format, vk::ImageAspectFlags aspectFlags) {
		vk::ImageViewCreateInfo imageViewCreateInfo{
		    .image    = image,
		    .viewType = vk::ImageViewType::e2D,
		    .format   = format,
		    .components =
		        {// no swizzle
				 .r = vk::ComponentSwizzle::eIdentity,
				 .g = vk::ComponentSwizzle::eIdentity,
				 .b = vk::ComponentSwizzle::eIdentity,
				 .a = vk::ComponentSwizzle::eIdentity
				},
		    .subresourceRange = {
		        .aspectMask = aspectFlags, .baseMipLevel = 0, .levelCount = 1, .baseArrayLayer = 0, .layerCount = 1
		    },
		};

		return vk::raii::ImageView(device, imageViewCreateInfo);
	}

	void createImageViews() {
		assert(swapChainImageViews.empty());
		swapChainImageViews.reserve(swapChainImages.size());
		for (auto &image : swapChainImages) {
			swapChainImageViews.emplace_back(
			    createImageView(image, swapChainSurfaceFormat.format, vk::ImageAspectFlagBits::eColor)
			);
		}
	}

	/*
	    Returns true if the device:
	    - supports geometry shaders
	    - supports required features
	    - supports a version later or equal to Vulkan 1.3
	    - has a queue family that supports graphics and present commands
	    - supports all the requires extensions specified in
	    - supports synchronization2
	   `requiredDeviceExtension`
	*/
	bool isDeviceSuitable(const vk::raii::PhysicalDevice &checkPhysicalDevice) {
		const auto checkDeviceProperties     = checkPhysicalDevice.getProperties();
		const auto checkDeviceFeatures       = checkPhysicalDevice.getFeatures();
		const auto queueFamilies             = checkPhysicalDevice.getQueueFamilyProperties();
		const auto availableDeviceExtensions = checkPhysicalDevice.enumerateDeviceExtensionProperties();

		const auto features = checkPhysicalDevice.template getFeatures2<
		    vk::PhysicalDeviceFeatures2,
		    vk::PhysicalDeviceVulkan11Features,
		    vk::PhysicalDeviceVulkan13Features,
		    vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT
		>();
		bool supportsRequiredFeatures =
		    features.template get<vk::PhysicalDeviceFeatures2>().features.samplerAnisotropy &&
		    features.template get<vk::PhysicalDeviceVulkan11Features>().shaderDrawParameters &&
		    features.template get<vk::PhysicalDeviceVulkan13Features>().dynamicRendering &&
		    features.template get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>().extendedDynamicState &&
		    features.template get<vk::PhysicalDeviceVulkan13Features>().synchronization2;

		const bool hasGeoShader   = checkDeviceFeatures.geometryShader;
		const bool isVulkan13Plus = checkDeviceProperties.apiVersion >= vk::ApiVersion13;

		bool hasGraphicsAndPresentQueueFamily = false;
		for (uint32_t qfpIndex = 0; qfpIndex < queueFamilies.size(); ++qfpIndex) {
			auto const &qfp = queueFamilies[qfpIndex];

			if ((qfp.queueFlags & vk::QueueFlagBits::eGraphics) &&
			    checkPhysicalDevice.getSurfaceSupportKHR(qfpIndex, *surface)) {
				hasGraphicsAndPresentQueueFamily = true;
				break;
			}
		}

		const bool supportsRequiredExtensions = std::ranges::all_of(
		    requiredDeviceExtension, [&availableDeviceExtensions](auto const &requiredDeviceExtension) {
			    return std::ranges::any_of(
			        availableDeviceExtensions, [requiredDeviceExtension](auto const &availableDeviceExtension) {
				        return strcmp(availableDeviceExtension.extensionName, requiredDeviceExtension) == 0;
			        }
			    );
		    }
		);

		return (
		    hasGeoShader && supportsRequiredFeatures && isVulkan13Plus && hasGraphicsAndPresentQueueFamily &&
		    supportsRequiredExtensions
		);
	}

	void pickPhysicalDevice() {
		// returns a vec of all devices that support vulkan on the machine
		auto physicalDevices = instance.enumeratePhysicalDevices();

		// no devices support vulkan, throw
		if (physicalDevices.empty()) {
			throw std::runtime_error("failed to find GPUs with Vulkan support!");
		}

		for (const auto &checkPhysicalDevice : physicalDevices) {
			if (isDeviceSuitable(checkPhysicalDevice)) {
				physicalDevice = checkPhysicalDevice;

				// the favored device is a discrete GPU; break if one is found
				if (checkPhysicalDevice.getProperties().deviceType == vk::PhysicalDeviceType::eDiscreteGpu) {
					break;
				}
			}
		}

		if (physicalDevice == nullptr) {
			throw std::runtime_error("failed to find a suitable GPU with required features!");
		}
	}

	void setupDebugMessenger() {
		if (!enableValidationLayers)
			return;

		// specifies all the severities the callback should be called for
		vk::DebugUtilsMessageSeverityFlagsEXT severityFlags(
		    vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning | vk::DebugUtilsMessageSeverityFlagBitsEXT::eError
		);

		// specifies all the message types the callback should be called for
		vk::DebugUtilsMessageTypeFlagsEXT messageTypeFlags(
		    vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral | vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance |
		    vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation
		);

		vk::DebugUtilsMessengerCreateInfoEXT createInfo{
		    .messageSeverity = severityFlags,
		    .messageType     = messageTypeFlags,
		    .pfnUserCallback = &debugCallback,
		};

		debugMessenger = vk::raii::DebugUtilsMessengerEXT(instance, createInfo);
	}

	void drawFrame() {
		// wait for the fence; swapchain image is still in use
		auto fenceResult = device.waitForFences(*inFlightFences[frameIndex], vk::True, UINT64_MAX);
		if (fenceResult != vk::Result::eSuccess) {
			throw std::runtime_error("failed to wait for fence!");
		}

		// acquire the next available swapchain image
		auto [result, imageIndex] =
		    swapChain.acquireNextImage(UINT64_MAX, *presentCompleteSemaphores[frameIndex], nullptr);

		// if acquisition failed and it isn't because of suboptimal surface
		// configuration, throw
		if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR) {
			assert(result == vk::Result::eTimeout || result == vk::Result::eNotReady);
			throw std::runtime_error("failed to acquire swap chain image!");
		}

		// THE FENCE ONLY RESETS IF WORK IS DONE to prevent deadlock
		device.resetFences(*inFlightFences[frameIndex]);

		updateUniformBuffer(frameIndex);

		recordCommandBuffer(imageIndex);
		queue.waitIdle();

		vk::PipelineStageFlags waitDestinationStageMask(vk::PipelineStageFlagBits::eColorAttachmentOutput);
		const vk::SubmitInfo   submitInfo{
		    .waitSemaphoreCount   = 1,
		    .pWaitSemaphores      = &*presentCompleteSemaphores[frameIndex],
		    .pWaitDstStageMask    = &waitDestinationStageMask,
		    .commandBufferCount   = 1,
		    .pCommandBuffers      = &*commandBuffers[frameIndex],
		    .signalSemaphoreCount = 1,
		    .pSignalSemaphores    = &*renderFinishedSemaphores[frameIndex]
		};

		queue.submit(submitInfo, *inFlightFences[frameIndex]);

		const vk::PresentInfoKHR presentInfoKHR{
		    .waitSemaphoreCount = 1,
		    .pWaitSemaphores    = &*renderFinishedSemaphores[frameIndex],
		    .swapchainCount     = 1,
		    .pSwapchains        = &*swapChain,
		    .pImageIndices      = &imageIndex
		};
		result = queue.presentKHR(presentInfoKHR);

		frameIndex = (frameIndex + 1) % MAX_FRAMES_IN_FLIGHT;

		/*
		    the swapchain is recreated AFTER presentation to ensure that the
		   semaphore to be signaled "presentCompleteSemaphores[frameIndex]" when
		   using acquireNextImage is properly consumed
		*/
		if (result == vk::Result::eErrorOutOfDateKHR || framebufferResized) {
			framebufferResized = false;
			recreateSwapChain();
			return;
		}
	}

	[[nodiscard]] vk::raii::ShaderModule createShaderModule(const std::vector<char> &code) const {
		vk::ShaderModuleCreateInfo createInfo{
		    .codeSize = code.size() * sizeof(char), .pCode = reinterpret_cast<const uint32_t *>(code.data())
		};
		vk::raii::ShaderModule shaderModule{device, createInfo};

		return shaderModule;
	}
	void createGraphicsPipeline() {
		const auto             shaderCode   = readFile("./shader.spv");
		vk::raii::ShaderModule shaderModule = createShaderModule(shaderCode);

		vk::PipelineShaderStageCreateInfo vertShaderStageInfo{
		    .stage  = vk::ShaderStageFlagBits::eVertex,
		    .module = shaderModule,
		    .pName  = "vertMain"        // name of the vertex shader in shader.slang
		};
		vk::PipelineShaderStageCreateInfo fragShaderStageInfo{
		    .stage  = vk::ShaderStageFlagBits::eFragment,
		    .module = shaderModule,
		    .pName  = "fragMain"        // name of the fragment shader in shader.slang
		};
		vk::PipelineShaderStageCreateInfo shaderStages[] = {vertShaderStageInfo, fragShaderStageInfo};

		auto                                   bindingDescription    = Vertex::getBindingDescription();
		auto                                   attributeDescriptions = Vertex::getAttributeDescriptions();
		vk::PipelineVertexInputStateCreateInfo vertexInputInfo{
		    .vertexBindingDescriptionCount   = 1,
		    .pVertexBindingDescriptions      = &bindingDescription,
		    .vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescriptions.size()),
		    .pVertexAttributeDescriptions    = attributeDescriptions.data()
		};

		vk::PipelineInputAssemblyStateCreateInfo inputAssembly{.topology = vk::PrimitiveTopology::eTriangleList};

		vk::PipelineViewportStateCreateInfo viewportState{.viewportCount = 1, .scissorCount = 1};

		std::vector<vk::DynamicState>      dynamicStates = {vk::DynamicState::eViewport, vk::DynamicState::eScissor};
		vk::PipelineDynamicStateCreateInfo dynamicState{
		    .dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()), .pDynamicStates = dynamicStates.data()
		};

		vk::PipelineRasterizationStateCreateInfo rasterizer{
		    .depthClampEnable        = vk::False,
		    .rasterizerDiscardEnable = vk::False,
		    .polygonMode             = vk::PolygonMode::eFill,
		    .cullMode                = vk::CullModeFlagBits::eBack,
		    .frontFace               = vk::FrontFace::eCounterClockwise,
		    .depthBiasEnable         = vk::False,
		    .lineWidth               = 1.0f
		};
		vk::PipelineMultisampleStateCreateInfo multisampling{
		    .rasterizationSamples = vk::SampleCountFlagBits::e1, .sampleShadingEnable = vk::False
		};

		vk::PipelineColorBlendAttachmentState colorBlendAttachment{
		    .blendEnable         = vk::True,
		    .srcColorBlendFactor = vk::BlendFactor::eSrcAlpha,
		    .dstColorBlendFactor = vk::BlendFactor::eOneMinusSrcAlpha,
		    .colorBlendOp        = vk::BlendOp::eAdd,
		    .srcAlphaBlendFactor = vk::BlendFactor::eOne,
		    .dstAlphaBlendFactor = vk::BlendFactor::eZero,
		    .alphaBlendOp        = vk::BlendOp::eAdd,
		    .colorWriteMask      = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG |
			                       vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA
		};

		vk::PipelineLayoutCreateInfo pipelineLayoutInfo{
		    .setLayoutCount = 1, .pSetLayouts = &*descriptorSetLayout, .pushConstantRangeCount = 0
		};

		pipelineLayout = vk::raii::PipelineLayout(device, pipelineLayoutInfo);

		vk::PipelineColorBlendStateCreateInfo colorBlending{
		    .logicOpEnable   = vk::False,
		    .logicOp         = vk::LogicOp::eCopy,
		    .attachmentCount = 1,
		    .pAttachments    = &colorBlendAttachment
		};

		vk::PipelineDepthStencilStateCreateInfo depthStencil{
		    .depthTestEnable = vk::True,        // whether the depth testing is enabled
		    .depthWriteEnable =
		        vk::True,        // whether writing to the depth image is enabled; the reason this can be off while
				                 // depth testing is enabled can be for the support of transparent objects (where it
				                 // still needs to pass the depth test, but should not overwrite the depth image)
		    .depthCompareOp = vk::CompareOp::eLess,        // eLess passes when the current depth < recorded depth
			                                               // (i.e., closer to the screen)
		    .depthBoundsTestEnable =
		        vk::False,        // if this is true, then minDepthBounds and maxDepthBounds need to be provided of
				                  // which depth testing is further checked to be within the range of min < DEPTH < max
		    .stencilTestEnable = vk::False
		};

		vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> pipelineCreateInfoChain = {
		    vk::GraphicsPipelineCreateInfo{
		        .stageCount          = 2,
		        .pStages             = shaderStages,
		        .pVertexInputState   = &vertexInputInfo,
		        .pInputAssemblyState = &inputAssembly,
		        .pViewportState      = &viewportState,
		        .pRasterizationState = &rasterizer,
		        .pMultisampleState   = &multisampling,
		        .pDepthStencilState  = &depthStencil,
		        .pColorBlendState    = &colorBlending,
		        .pDynamicState       = &dynamicState,
		        .layout              = pipelineLayout,
		        .renderPass          = nullptr,
		    },
		    vk::PipelineRenderingCreateInfo{
		        .colorAttachmentCount    = 1,
		        .pColorAttachmentFormats = &swapChainSurfaceFormat.format,
		        .depthAttachmentFormat   = findDepthFormat(),
		    }
		};

		graphicsPipeline =
		    vk::raii::Pipeline(device, nullptr, pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>());
	};

	void transition_image_layout(
	    vk::Image               image,
	    vk::ImageLayout         old_layout,
	    vk::ImageLayout         new_layout,
	    vk::AccessFlags2        src_access_mask,
	    vk::AccessFlags2        dst_access_mask,
	    vk::PipelineStageFlags2 src_stage_mask,
	    vk::PipelineStageFlags2 dst_stage_mask,
	    vk::ImageAspectFlags    image_aspect_flags
	) {
		/*
		    from some research:
		    .oldLayout = old_layout,
		    .newLayout = new_layout,

		    The reason the layout is changed is to tell Vulkan exactly what the
		   image is going to be used for. For example, a hypothetical "read"
		   layout optimizes for reads, of which the internal structure and
		   possible cache or compression is set up to operate faster reads. If
		   the image is then changed to a hypothetical "write" layout, it may
		   clear some of the cache and apply different optimization strategies.
		   The old layout should generally match what it actually was, with the
		   exception of "eUndefined", as that just tells it that you don't care
		   about what was in the old layout; just make it congruent to the new
		   layout.

		    However, the underlying pixel data generally stays the same.
		*/
		vk::ImageMemoryBarrier2 barrier = {
		    .srcStageMask        = src_stage_mask,
		    .srcAccessMask       = src_access_mask,
		    .dstStageMask        = dst_stage_mask,
		    .dstAccessMask       = dst_access_mask,
		    .oldLayout           = old_layout,
		    .newLayout           = new_layout,
		    .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		    .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		    .image               = image,
		    .subresourceRange    = {
		        .aspectMask     = image_aspect_flags,
		        .baseMipLevel   = 0,
		        .levelCount     = 1,
		        .baseArrayLayer = 0,
		        .layerCount     = 1
		    }
		};
		vk::DependencyInfo dependency_info = {
		    .dependencyFlags = {}, .imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &barrier
		};
		commandBuffers[frameIndex].pipelineBarrier2(dependency_info);
	}

	void createCommandPool() {
		vk::CommandPoolCreateInfo poolInfo{
		    .flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer, .queueFamilyIndex = queueIndex
		};
		commandPool = vk::raii::CommandPool(device, poolInfo);
	}
	void createCommandBuffers() {
		vk::CommandBufferAllocateInfo allocInfo{
		    .commandPool        = commandPool,
		    .level              = vk::CommandBufferLevel::ePrimary,
		    .commandBufferCount = MAX_FRAMES_IN_FLIGHT
		};
		commandBuffers = vk::raii::CommandBuffers(device, allocInfo);
	}
	void recordCommandBuffer(uint32_t imageIndex) {
		commandBuffers[frameIndex].begin({});

		// Transition the swapchain image layout for rendering
		transition_image_layout(
		    swapChainImages[imageIndex],
		    vk::ImageLayout::eUndefined,
		    vk::ImageLayout::eColorAttachmentOptimal,
		    {},
		    vk::AccessFlagBits2::eColorAttachmentWrite,
		    vk::PipelineStageFlagBits2::eColorAttachmentOutput,
		    vk::PipelineStageFlagBits2::eColorAttachmentOutput,
		    vk::ImageAspectFlagBits::eColor
		);

		// transition the depth image to depth attachment optimal layout
		transition_image_layout(
		    *depthImage,
		    vk::ImageLayout::eUndefined,
		    vk::ImageLayout::eDepthAttachmentOptimal,
		    vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
		    vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
		    vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
		    vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
		    vk::ImageAspectFlagBits::eDepth
		);

		// Set up the color attachment
		vk::ClearValue              clearColor          = vk::ClearColorValue(0.0f, 0.0f, 0.0f, 1.0f);
		vk::RenderingAttachmentInfo colorAttachmentInfo = {
		    .imageView   = swapChainImageViews[imageIndex],
		    .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,        // an image is arranged for efficient
			                                                                // use as a color attachment during
			                                                                // rendering
		    .loadOp      = vk::AttachmentLoadOp::eClear,         // clear the attachment to a specified value at the
			                                                     // beginning of a rendering pass (cleared to the value
			                                                     // of .clearValue)
		    .storeOp     = vk::AttachmentStoreOp::eStore,        // specifies that the resulting image should be stored
			                                                     // after the render pass (required since the image must
			                                                     // be there when it is presented, which comes after the
			                                                     // render pass)
		    .clearValue  = clearColor,
		};

		// set up the depth attachment
		vk::ClearValue              clearDepth          = vk::ClearDepthStencilValue(1.0f, 0);
		vk::RenderingAttachmentInfo depthAttachmentInfo = {
		    .imageView   = depthImageView,
		    .imageLayout = vk::ImageLayout::eDepthAttachmentOptimal,
		    .loadOp      = vk::AttachmentLoadOp::eClear,        // eClear clears the stencil to clearValue
		    .storeOp     = vk::AttachmentStoreOp::eDontCare,
		    .clearValue  = clearDepth
		};

		// Set up the rendering info
		vk::RenderingInfo renderingInfo = {
		    .renderArea           = {.offset = {0, 0}, .extent = swapChainExtent},
		    .layerCount           = 1,
		    .colorAttachmentCount = 1,
		    .pColorAttachments    = &colorAttachmentInfo,
		    .pDepthAttachment     = &depthAttachmentInfo,
		};

		// Begin rendering
		commandBuffers[frameIndex].beginRendering(renderingInfo);

		// Rendering commands will go here
		commandBuffers[frameIndex].bindPipeline(vk::PipelineBindPoint::eGraphics, *graphicsPipeline);

		commandBuffers[frameIndex].setViewport(
		    0,
		    vk::Viewport(
		        0.0f,
		        static_cast<float>(swapChainExtent.height),
		        static_cast<float>(swapChainExtent.width),
		        -static_cast<float>(swapChainExtent.height),
		        0.0f,
		        1.0f
		    )
		);
		commandBuffers[frameIndex].setScissor(0, vk::Rect2D(vk::Offset2D(0, 0), swapChainExtent));

		commandBuffers[frameIndex].bindVertexBuffers(0, *vertexBuffer, {0});
		commandBuffers[frameIndex].bindIndexBuffer(
		    *indexBuffer, 0, vk::IndexTypeValue<decltype(indices)::value_type>::value
		);
		commandBuffers[frameIndex].bindDescriptorSets(
		    vk::PipelineBindPoint::eGraphics, pipelineLayout, 0, *descriptorSets[frameIndex], nullptr
		);
		commandBuffers[frameIndex].drawIndexed(static_cast<uint32_t>(indices.size()), 1, 0, 0, 0);

		// End rendering
		commandBuffers[frameIndex].endRendering();

		// Transition the image layout for presentation
		transition_image_layout(
		    swapChainImages[imageIndex],
		    vk::ImageLayout::eColorAttachmentOptimal,
		    vk::ImageLayout::ePresentSrcKHR,
		    vk::AccessFlagBits2::eColorAttachmentWrite,
		    {},
		    vk::PipelineStageFlagBits2::eColorAttachmentOutput,
		    vk::PipelineStageFlagBits2::eBottomOfPipe,
		    vk::ImageAspectFlagBits::eColor
		);

		commandBuffers[frameIndex].end();
	}

	void createSyncObjects() {
		assert(presentCompleteSemaphores.empty() && renderFinishedSemaphores.empty() && inFlightFences.empty());

		// create render semaphores, present semaphores, and swapchain image
		// fences relative to the number of frames in flgith
		for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
			presentCompleteSemaphores.emplace_back(device, vk::SemaphoreCreateInfo());
			renderFinishedSemaphores.emplace_back(device, vk::SemaphoreCreateInfo());
			inFlightFences.emplace_back(
			    device,

			    // initial state is signalled, meaning that the fence is free
			    vk::FenceCreateInfo{.flags = vk::FenceCreateFlagBits::eSignaled}
			);
		}
	}

	void cleanupSwapChain() {
		swapChainImages.clear();
		swapChainImageViews.clear();
		swapChain = nullptr;        // implicit vk::raii::Swapchain(nullptr) then move
		                            // operation
	}
	void recreateSwapChain() {
		// defer swapchain recreation until the window isn't minimized
		int width = 0, height = 0;
		glfwGetFramebufferSize(window, &width, &height);
		while ((width == 0 || height == 0) && !glfwWindowShouldClose(window)) {
			glfwGetFramebufferSize(window, &width, &height);
			glfwWaitEvents();
		}

		// final check to ensure window is still valid
		if (glfwWindowShouldClose(window)) {
			return;
		}
		// wait until the device is idle; should not be touching resources
		// currently being used
		device.waitIdle();

		cleanupSwapChain();
		createSwapChain();
		createImageViews();
		createDepthResources();
	}

	void initWindow() {
		// GLFW was originally designed to create an OpenGL context, disable it
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

		// allow the window to be resized
		glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

		constexpr uint32_t WIDTH  = 800;
		constexpr uint32_t HEIGHT = 600;

		window = glfwCreateWindow(WIDTH, HEIGHT, "Vulkan", nullptr, nullptr);

		// internally attaches "this" to window; useful for callbacks that pass
		// in "window" but you also need access to "this"
		glfwSetWindowUserPointer(window, this);

		// runs a callback when the window is resized
		glfwSetFramebufferSizeCallback(window, framebufferResizeCallback);
	}

	/*
	    Returns the index of the first memory type that is allowed by typeFilter
	    and has at least all the flags in properties (extra flags are fine).

	    A memory "type" is not actually a type; think "memory option". Each one
	    has a set of property flags and a heap (e.g. VRAM or system RAM).

	    typeFilter comes from memoryTypeBits: bit i is set if the resource
	    can use memory type i.

	    Example:
	    type 0: DeviceLocal                  (VRAM heap)
	    type 1: HostVisible | HostCoherent   (RAM heap)
	    type 2: HostVisible                  (RAM heap)

	    typeFilter = 0b0101 (driver says types 0 and 2 are allowed, but type 1
	   is not) properties = HostVisible

	    Result: 3. Explanation:
	    - type 0 is not allowed, it does not have "HostVisible"
	    - type 1 is not allowed, it does not exist in the type filter
	    - type 2 is allowed, it passes the filter and contains "HostVisible"
	*/
	uint32_t findMemoryType(uint32_t typeFilter, vk::MemoryPropertyFlags properties) {
		vk::PhysicalDeviceMemoryProperties memProperties = physicalDevice.getMemoryProperties();
		for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
			if ((typeFilter & (1 << i)) &&        // is the memory type at this current index supported?
			    (memProperties.memoryTypes[i].propertyFlags & properties) ==        // if it is supported, does it also
			                                                                        // support the properties needed?
			        properties) {
				return i;
			}
		}

		throw std::runtime_error("failed to find suitable memory type!");
	}

	std::pair<vk::raii::Buffer, vk::raii::DeviceMemory>
	    createBuffer(vk::DeviceSize size, vk::BufferUsageFlags usage, vk::MemoryPropertyFlags properties) {
		vk::BufferCreateInfo bufferInfo{
		    .size        = size,
		    .usage       = usage,
		    .sharingMode = vk::SharingMode::eExclusive        // owned by a single queue family
		};
		vk::raii::Buffer buffer =
		    vk::raii::Buffer(device, bufferInfo);        // creates the buffer object but does not allocate any memory
		vk::MemoryRequirements memRequirements = buffer.getMemoryRequirements();
		vk::MemoryAllocateInfo allocInfo{
		    .allocationSize  = memRequirements.size,
		    .memoryTypeIndex =        // the index of the memory type that satisfies
			                          // requirements
		    findMemoryType(memRequirements.memoryTypeBits, properties)
		};

		// allocates the actual memory
		vk::raii::DeviceMemory bufferMemory = vk::raii::DeviceMemory(device, allocInfo);
		buffer.bindMemory(*bufferMemory, 0);        // Associate buffer with the allocated memory at offset 0. The
		                                            // reason "bindMemory" is a separate step is to enable one
		                                            // allocation to be used by multiple buffers (for example, buffer1
		                                            // with offset 0, buffer 2 of offset 64, etc., provided memory
		                                            // requirements and alignment are saisfied).
		                                            //
		                                            // We are only allocating one buffer to the
		                                            // memory for now, so this only happens once

		return {std::move(buffer), std::move(bufferMemory)};
	}

	/*
	    Creates a command buffer meant to be used once.
	*/
	vk::raii::CommandBuffer beginSingleTimeCommands() {
		vk::CommandBufferAllocateInfo allocInfo{
		    .commandPool = commandPool, .level = vk::CommandBufferLevel::ePrimary, .commandBufferCount = 1
		};
		vk::raii::CommandBuffer commandBuffer = std::move(vk::raii::CommandBuffers(device, allocInfo).front());

		vk::CommandBufferBeginInfo beginInfo{.flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit};
		commandBuffer.begin(beginInfo);

		return std::move(commandBuffer);
	}

	/*
	    Dispatches the buffer meant to be used once.
	*/
	void endSingleTimeCommands(vk::raii::CommandBuffer &&commandBuffer) {
		commandBuffer.end();

		vk::SubmitInfo submitInfo{.commandBufferCount = 1, .pCommandBuffers = &*commandBuffer};
		queue.submit(submitInfo, nullptr);
		queue.waitIdle();
	}

	// copies src buffer into dst buffer by creating a third intermediary buffer
	// that submits a buffer copy command to be executed in the gpu
	void copyBuffer(vk::raii::Buffer &srcBuffer, vk::raii::Buffer &dstBuffer, vk::DeviceSize size) {
		vk::raii::CommandBuffer commandCopyBuffer = beginSingleTimeCommands();
		commandCopyBuffer.copyBuffer(*srcBuffer, *dstBuffer, vk::BufferCopy{.size = size});
		endSingleTimeCommands(std::move(commandCopyBuffer));
	}

	void loadModel() {
		tinyobj::attrib_t                attrib;
		std::vector<tinyobj::shape_t>    shapes;
		std::vector<tinyobj::material_t> materials;
		std::string                      warn, err;

		if (!tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, MODEL_PATH.c_str())) {
			throw std::runtime_error(warn + err);
		}

		std::unordered_map<Vertex, uint32_t> uniqueVertices{};
		for (const auto &shape : shapes) {
			for (const auto &index : shape.mesh.indices) {
				Vertex vertex{
				    .pos =
				        {attrib.vertices[3 * index.vertex_index + 0],
						 attrib.vertices[3 * index.vertex_index + 1],
						 attrib.vertices[3 * index.vertex_index + 2]},
				    .color    = {1.0f, 1.0f, 1.0f},
				    .texCoord = {
				        attrib.texcoords[2 * index.texcoord_index + 0],
				        1.0f - attrib.texcoords[2 * index.texcoord_index + 1]        // vertial axis is flipped
				    },
				};

				auto [it, inserted] = uniqueVertices.insert({vertex, static_cast<uint32_t>(vertices.size())});
				if (inserted) {
					vertices.push_back(vertex);
				}

				indices.push_back(it->second);
			}
		}
	}

	void createVertexBuffer() {
		vk::DeviceSize bufferSize = sizeof(vertices[0]) * vertices.size();

		auto [stagingBuffer, stagingBufferMemory] = createBuffer(
		    bufferSize,
		    vk::BufferUsageFlagBits::eTransferSrc,               // the staging buffer
			                                                     // functions as a transfer
			                                                     // origin
		    vk::MemoryPropertyFlagBits::eHostVisible |           // the staging buffer is
			                                                     // visible to the host
		        vk::MemoryPropertyFlagBits::eHostCoherent        // Host coherent means that CPU writes to
				                                                 // a memory allocation become visible to
				                                                 // the GPU without you having to
				                                                 // explicitly flush those writes. If there
				                                                 // is no host coherence, flushing makes
				                                                 // host writes available to the device for
				                                                 // non-coherent memory
		);

		// map the memory to get a pointer to use memcpy on, then unmap
		void *dataStaging = stagingBufferMemory.mapMemory(0, bufferSize);
		memcpy(dataStaging, vertices.data(), bufferSize);
		stagingBufferMemory.unmapMemory();

		std::tie(vertexBuffer, vertexBufferMemory) = createBuffer(
		    bufferSize,
		    vk::BufferUsageFlagBits::eVertexBuffer |          // the vertex buffer
		        vk::BufferUsageFlagBits::eTransferDst,        // the vertex buffer
				                                              // accepts data transfer
		    vk::MemoryPropertyFlagBits::eDeviceLocal          // the vertex buffer is
			                                                  // local to the gpu
		);

		// copy stagingBuffer (which is visible to the host) to the vertex
		// buffer (which is local to the device)
		copyBuffer(stagingBuffer, vertexBuffer, bufferSize);
	}
	void createIndexBuffer() {
		vk::DeviceSize bufferSize                 = sizeof(indices[0]) * indices.size();
		auto [stagingBuffer, stagingBufferMemory] = createBuffer(
		    bufferSize,
		    vk::BufferUsageFlagBits::eTransferSrc,
		    vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent
		);

		void *dataStaging = stagingBufferMemory.mapMemory(0, bufferSize);
		memcpy(dataStaging, indices.data(), bufferSize);
		stagingBufferMemory.unmapMemory();

		std::tie(indexBuffer, indexBufferMemory) = createBuffer(
		    bufferSize,
		    vk::BufferUsageFlagBits::eIndexBuffer | vk::BufferUsageFlagBits::eTransferDst,
		    vk::MemoryPropertyFlagBits::eDeviceLocal
		);

		copyBuffer(stagingBuffer, indexBuffer, bufferSize);
	}

	static void framebufferResizeCallback(GLFWwindow *window, int width, int height) {
		auto app = reinterpret_cast<HelloTriangleApplication *>(
		    glfwGetWindowUserPointer(window)        // a point to the current HelloTriangleApplication, set from
			                                        // glfwSetWindowUserPointer
		);
		app->framebufferResized = true;
	}

	void createDescriptorSetLayout() {
		std::array<vk::DescriptorSetLayoutBinding, 2> bindings{
		    {{.binding         = 0,
			  .descriptorType  = vk::DescriptorType::eUniformBuffer,
			  .descriptorCount = 1,
			  .stageFlags      = vk::ShaderStageFlagBits::eVertex},
			 {.binding         = 1,
			  .descriptorType  = vk::DescriptorType::eCombinedImageSampler,
			  .descriptorCount = 1,
			  .stageFlags      = vk::ShaderStageFlagBits::eFragment}}
		};
		vk::DescriptorSetLayoutCreateInfo layoutInfo{.bindingCount = 2, .pBindings = bindings.data()};
		descriptorSetLayout = vk::raii::DescriptorSetLayout(device, layoutInfo);
	}

	void createUniformBuffers() {
		for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
			vk::DeviceSize bufferSize = sizeof(UniformBufferObject);
			auto [buffer, bufferMem]  = createBuffer(
			    bufferSize,
			    vk::BufferUsageFlagBits::eUniformBuffer,
			    vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent
			);
			uniformBuffers.emplace_back(std::move(buffer));
			uniformBuffersMemory.emplace_back(std::move(bufferMem));

			// store the mapped memory so data can be written into the mapped
			// region later on
			uniformBuffersMapped.emplace_back(uniformBuffersMemory.back().mapMemory(0, bufferSize));
		}
	}

	void updateUniformBuffer(uint32_t currentImage) {
		static auto startTime = std::chrono::high_resolution_clock::now();

		auto  currentTime = std::chrono::high_resolution_clock::now();
		float time        = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - startTime).count();

		UniformBufferObject ubo{
		    .model = rotate(glm::mat4(1.0f), time * glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f)),
		    .view  = lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f)),
		    .proj  = glm::perspective(
		        glm::radians(45.0f),
		        static_cast<float>(swapChainExtent.width) / static_cast<float>(swapChainExtent.height),
		        0.1f,
		        10.0f
		    )
		};

		memcpy(uniformBuffersMapped[currentImage], &ubo, sizeof(ubo));
	}

	void createDescriptorPool() {
		// allocate enough memory for the specified number of descriptors of each type
		std::array<vk::DescriptorPoolSize, 2> poolSize{
		    {{.type = vk::DescriptorType::eUniformBuffer, .descriptorCount = MAX_FRAMES_IN_FLIGHT},
			 {.type = vk::DescriptorType::eCombinedImageSampler, .descriptorCount = MAX_FRAMES_IN_FLIGHT}}
		};
		vk::DescriptorPoolCreateInfo poolInfo{
		    .flags         = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
		    .maxSets       = MAX_FRAMES_IN_FLIGHT,
		    .poolSizeCount = static_cast<uint32_t>(poolSize.size()),
		    .pPoolSizes    = poolSize.data()
		};
		descriptorPool = vk::raii::DescriptorPool(device, poolInfo);
	}

	void createDescriptorSets() {
		std::vector<vk::DescriptorSetLayout> layouts(MAX_FRAMES_IN_FLIGHT, *descriptorSetLayout);
		vk::DescriptorSetAllocateInfo        allocInfo{
		    .descriptorPool     = descriptorPool,
		    .descriptorSetCount = static_cast<uint32_t>(layouts.size()),
		    .pSetLayouts        = layouts.data()
		};

		descriptorSets = device.allocateDescriptorSets(allocInfo);

		for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
			vk::DescriptorBufferInfo bufferInfo{
			    .buffer = uniformBuffers[i], .offset = 0, .range = sizeof(UniformBufferObject)
			};
			vk::DescriptorImageInfo imageInfo{
			    .sampler     = textureSampler,
			    .imageView   = textureImageView,
			    .imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal
			};
			std::array<vk::WriteDescriptorSet, 2> descriptorWrites{
			    {{.dstSet          = descriptorSets[i],
				  .dstBinding      = 0,
				  .dstArrayElement = 0,
				  .descriptorCount = 1,
				  .descriptorType  = vk::DescriptorType::eUniformBuffer,
				  .pBufferInfo     = &bufferInfo},
				 {.dstSet          = descriptorSets[i],
				  .dstBinding      = 1,
				  .dstArrayElement = 0,
				  .descriptorCount = 1,
				  .descriptorType  = vk::DescriptorType::eCombinedImageSampler,
				  .pImageInfo      = &imageInfo}}
			};

			device.updateDescriptorSets(descriptorWrites, {});
		}
	}

	std::pair<vk::raii::Image, vk::raii::DeviceMemory> createImage(
	    uint32_t                width,
	    uint32_t                height,
	    uint32_t                mipLevels,
	    vk::Format              format,
	    vk::ImageTiling         tiling,
	    vk::ImageUsageFlags     usage,
	    vk::MemoryPropertyFlags properties
	) {
		vk::ImageCreateInfo imageInfo{
		    .imageType   = vk::ImageType::e2D,
		    .format      = format,
		    .extent      = {width, height, 1},
		    .mipLevels   = mipLevels,
		    .arrayLayers = 1,
		    .samples     = vk::SampleCountFlagBits::e1,
		    .tiling      = tiling,
		    .usage       = usage,
		    .sharingMode = vk::SharingMode::eExclusive
		};

		vk::raii::Image image = vk::raii::Image(device, imageInfo);

		vk::MemoryRequirements memRequirements = image.getMemoryRequirements();
		vk::MemoryAllocateInfo allocInfo{
		    .allocationSize  = memRequirements.size,
		    .memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, properties)
		};
		vk::raii::DeviceMemory imageMemory = vk::raii::DeviceMemory(device, allocInfo);
		image.bindMemory(imageMemory, 0);

		return {std::move(image), std::move(imageMemory)};
	}

	// loads an image, stages it, then copies the staging buffer to the gpu
	void createTextureImage() {
		int            texWidth, texHeight, texChannels;
		stbi_uc       *pixels    = stbi_load(TEXTURE_PATH.c_str(), &texWidth, &texHeight, &texChannels, STBI_rgb_alpha);
		vk::DeviceSize imageSize = texWidth * texHeight * 4;

		if (!pixels) {
			throw std::runtime_error("failed to load texture image!");
		}

		mipLevels = static_cast<uint32_t>(std::floor(std::log2(std::max(texWidth, texHeight)))) + 1;

		auto [stagingBuffer, stagingBufferMemory] = createBuffer(
		    imageSize,
		    vk::BufferUsageFlagBits::eTransferSrc,
		    vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent
		);

		void *data = stagingBufferMemory.mapMemory(0, imageSize);
		memcpy(data, pixels, imageSize);
		stagingBufferMemory.unmapMemory();

		stbi_image_free(pixels);

		std::tie(textureImage, textureImageMemory) = createImage(
		    texWidth,
		    texHeight,
		    mipLevels,
		    vk::Format::eR8G8B8A8Srgb,
		    vk::ImageTiling::eOptimal,
		    vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferSrc |
		        vk::ImageUsageFlagBits::eTransferDst,
		    vk::MemoryPropertyFlagBits::eDeviceLocal
		);

		vk::raii::CommandBuffer commandBuffer = beginSingleTimeCommands();
		transitionImageLayout(
		    commandBuffer, textureImage, vk::ImageLayout::eUndefined, vk::ImageLayout::eTransferDstOptimal, mipLevels
		);
		copyBufferToImage(
		    commandBuffer,
		    stagingBuffer,
		    textureImage,
		    static_cast<uint32_t>(texWidth),
		    static_cast<uint32_t>(texHeight)
		);
		generateMipmaps(commandBuffer, textureImage, vk::Format::eR8G8B8A8Srgb, texWidth, texHeight, mipLevels);
		endSingleTimeCommands(std::move(commandBuffer));
	}

	void transitionImageLayout(
	    vk::raii::CommandBuffer &commandBuffer,
	    const vk::raii::Image   &image,
	    vk::ImageLayout          oldLayout,
	    vk::ImageLayout          newLayout,
	    uint32_t                 mipLevels
	) {
		vk::ImageMemoryBarrier barrier{
		    .oldLayout           = oldLayout,
		    .newLayout           = newLayout,
		    .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
		    .dstQueueFamilyIndex = vk::QueueFamilyIgnored,
		    .image               = image,
		    .subresourceRange    = {
		        .aspectMask = vk::ImageAspectFlagBits::eColor, .levelCount = mipLevels, .layerCount = 1
		    }
		};

		/*
		    sourceStage			Which earlier work must finish first?
		    srcAccessMask		Which writes from that work must be flushed (made available)?
		    destinationStage	Which later work must wait?
		    dstAccessMask		Which accesses must be able to see the result (made visible)?
		*/
		vk::PipelineStageFlags sourceStage;
		vk::PipelineStageFlags destinationStage;
		if (oldLayout == vk::ImageLayout::eUndefined && newLayout == vk::ImageLayout::eTransferDstOptimal) {
			barrier.srcAccessMask = {};
			barrier.dstAccessMask = vk::AccessFlagBits::eTransferWrite;

			sourceStage      = vk::PipelineStageFlagBits::eTopOfPipe;
			destinationStage = vk::PipelineStageFlagBits::eTransfer;
		} else if (
		    oldLayout == vk::ImageLayout::eTransferDstOptimal && newLayout == vk::ImageLayout::eShaderReadOnlyOptimal
		) {
			barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
			barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

			sourceStage      = vk::PipelineStageFlagBits::eTransfer;
			destinationStage = vk::PipelineStageFlagBits::eFragmentShader;
		} else {
			throw std::invalid_argument("unsupported layout transition!");
		}

		/*
		    The first and second arguments for pipelineBarrier is 'sourceStage' (what we need to wait for) and
		   'destinationStage' (what stage of the pipeline to resume). Intuitively, it may seem like 'sourceStage' is
		   redundant, because graphics pipeline stages are linear, and so it may seem logical to assume that once it
		   reaches a later stage, it's guranteed that a previous stage will be processed. This isn't true. A GPU
		   distributes tasks, and some tasks may finish early and move on to the next stage.
		 */
		commandBuffer.pipelineBarrier(sourceStage, destinationStage, {}, {}, nullptr, barrier);
	}

	void copyBufferToImage(
	    vk::raii::CommandBuffer &commandBuffer,
	    const vk::raii::Buffer  &buffer,
	    vk::raii::Image         &image,
	    uint32_t                 width,
	    uint32_t                 height
	) {
		vk::BufferImageCopy region{
		    .bufferOffset = 0,

		    // Special case when bufferRowLength or bufferImageHeight are set to 0 (implies tight packing of the image
		    // of that axis).
		    // If it is non-zero, Vulkan skips the padding region. For example, if the bufferRowLength = 100, but the
		    // image is only 64px long, Vulkan will skip the remaining 36 pixels when copying the image.
		    .bufferRowLength   = 0,
		    .bufferImageHeight = 0,

		    .imageSubresource =
		        {.aspectMask = vk::ImageAspectFlagBits::eColor, .mipLevel = 0, .baseArrayLayer = 0, .layerCount = 1},
		    .imageOffset = {0, 0, 0},
		    .imageExtent = {width, height, 1}
		};
		commandBuffer.copyBufferToImage(buffer, image, vk::ImageLayout::eTransferDstOptimal, region);
	}

	void createTextureImageView() {
		textureImageView = createImageView(*textureImage, vk::Format::eR8G8B8A8Srgb, vk::ImageAspectFlagBits::eColor);
	}

	void generateMipmaps(
	    vk::raii::CommandBuffer &commandBuffer,
	    vk::raii::Image         &image,
	    vk::Format               imageFormat,
	    int32_t                  texWidth,
	    int32_t                  texHeight,
	    uint32_t                 mipLevels
	) {
		// check that it supports linear sampling
		vk::FormatProperties formatProperties = physicalDevice.getFormatProperties(imageFormat);
		if (!(formatProperties.optimalTilingFeatures & vk::FormatFeatureFlagBits::eSampledImageFilterLinear)) {
			throw std::runtime_error("texture image format does not support linear blitting!");
		}

		/*
		    srcAccessMask: the kind of earlier write whose results must be flushed. It aims to get new data out of the
		    writer's cache.
		    dstAccessMask: the kind of access coming next. It aims to stop that access from seeing stale cached data.
		    oldLayout: the current arrangement, so the driver knows what it's converting from. UNDEFINED means you don't
		    care about the contents.
		    newLayout: the arrangement needed from now on. If it equals oldLayout, no conversion happens.
		*/
		vk::ImageMemoryBarrier barrier = {
		    .srcAccessMask       = vk::AccessFlagBits::eTransferWrite,
		    .dstAccessMask       = vk::AccessFlagBits::eShaderRead,
		    .oldLayout           = vk::ImageLayout::eTransferDstOptimal,
		    .newLayout           = vk::ImageLayout::eShaderReadOnlyOptimal,
		    .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
		    .dstQueueFamilyIndex = vk::QueueFamilyIgnored,
		    .image               = image,
		    .subresourceRange    = {.aspectMask = vk::ImageAspectFlagBits::eColor, .levelCount = 1, .layerCount = 1}
		};

		int32_t mipWidth  = texWidth;
		int32_t mipHeight = texHeight;

		// each mip level waits for the previous mip to be fully generated and then uses that as the reference for the
		// next mip level
		for (uint32_t i = 1; i < mipLevels; i++) {
			// first barrier: make it safe for blitting
			barrier.subresourceRange.baseMipLevel = i - 1;
			barrier.oldLayout                     = vk::ImageLayout::eTransferDstOptimal;
			barrier.newLayout                     = vk::ImageLayout::eTransferSrcOptimal;
			barrier.srcAccessMask                 = vk::AccessFlagBits::eTransferWrite;
			barrier.dstAccessMask                 = vk::AccessFlagBits::eTransferRead;

			commandBuffer.pipelineBarrier(
			    vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eTransfer, {}, {}, {}, barrier
			);

			vk::ImageBlit blit = {
			    .srcSubresource = {.aspectMask = vk::ImageAspectFlagBits::eColor, .mipLevel = i - 1, .layerCount = 1},
			    .srcOffsets     = std::array<vk::Offset3D, 2>({{}, {mipWidth, mipHeight, 1}}),
			    .dstSubresource = {.aspectMask = vk::ImageAspectFlagBits::eColor, .mipLevel = i, .layerCount = 1},
			    .dstOffsets     = std::array<vk::Offset3D, 2>(
			        {{}, {1 < mipWidth ? mipWidth / 2 : 1, 1 < mipHeight ? mipHeight / 2 : 1, 1}}
			    )
			};

			commandBuffer.blitImage(
			    image,
			    vk::ImageLayout::eTransferSrcOptimal,
			    image,
			    vk::ImageLayout::eTransferDstOptimal,
			    blit,
			    vk::Filter::eLinear
			);

			// second barrier: prepare the new mip source for
			barrier.oldLayout     = vk::ImageLayout::eTransferSrcOptimal;
			barrier.newLayout     = vk::ImageLayout::eShaderReadOnlyOptimal;
			barrier.srcAccessMask = vk::AccessFlagBits::eTransferRead;
			barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;
			commandBuffer.pipelineBarrier(
			    vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eFragmentShader, {}, {}, {}, barrier
			);

			if (1 < mipWidth) {
				mipWidth /= 2;
			}
			if (1 < mipHeight) {
				mipHeight /= 2;
			}
		}
	}

	// finds a candidate format that supports the required features
	// if tiling is eLinear, linearTilingFeatures are checked; if tiling is eOptimal, optimalTilingFeatures are checked
	vk::Format findSupportedFormat(
	    const std::vector<vk::Format> &candidates, vk::ImageTiling tiling, vk::FormatFeatureFlags features
	) {
		for (const auto format : candidates) {
			vk::FormatProperties props = physicalDevice.getFormatProperties(format);

			if (((tiling == vk::ImageTiling::eLinear) && ((props.linearTilingFeatures & features) == features)) ||
			    ((tiling == vk::ImageTiling::eOptimal) && ((props.optimalTilingFeatures & features) == features))) {
				return format;
			}
		}

		throw std::runtime_error("failed to find supported format!");
	}

	vk::Format findDepthFormat() {
		return findSupportedFormat(
		    {vk::Format::eD32Sfloat, vk::Format::eD32SfloatS8Uint, vk::Format::eD24UnormS8Uint},
		    vk::ImageTiling::eOptimal,
		    vk::FormatFeatureFlagBits::eDepthStencilAttachment
		);
	}

	void createTextureSampler() {
		vk::PhysicalDeviceProperties properties = physicalDevice.getProperties();
		vk::SamplerCreateInfo        samplerInfo{
		    .magFilter = vk::Filter::eLinear,        // magnification filter: Used when a texture is enlarged on screen.
		    .minFilter = vk::Filter::eLinear,        // minification filter: Used when a texture is shrunk on screen.
		    .mipmapMode = vk::SamplerMipmapMode::eLinear,        // chooses a mipmap level depending on how large it
			                                                     // is on the screen

			// address mode is how the image should behave when sampled out of bounds
		    .addressModeU = vk::SamplerAddressMode::eRepeat,
		    .addressModeV = vk::SamplerAddressMode::eRepeat,
		    .addressModeW = vk::SamplerAddressMode::eRepeat,

		    // LOD (level of detail) the sampler uses to choose the correct mip level
		    // calculated by clamp(TRUE_LOD + mipLodBias, minLod, maxLod)
		    .mipLodBias = 0.0f,

		    .anisotropyEnable = vk::True,
		    .maxAnisotropy    = properties.limits.maxSamplerAnisotropy,
		    .compareEnable    = vk::False,
		    .compareOp        = vk::CompareOp::eAlways,

		    .minLod = 0.0f,
		    .maxLod = 0.0f,

		    .borderColor             = vk::BorderColor::eIntOpaqueBlack,
		    .unnormalizedCoordinates = vk::False,        // specifies whether the texture is sampled on an axis from 0
			                                             // to 1 (false) or [0, texDimension]
		};
		textureSampler = vk::raii::Sampler(device, samplerInfo);
	};

	void createDepthResources() {
		vk::Format depthFormat                 = findDepthFormat();
		std::tie(depthImage, depthImageMemory) = createImage(
		    swapChainExtent.width,
		    swapChainExtent.height,
		    1,
		    depthFormat,
		    vk::ImageTiling::eOptimal,
		    vk::ImageUsageFlagBits::eDepthStencilAttachment,
		    vk::MemoryPropertyFlagBits::eDeviceLocal
		);
		depthImageView = createImageView(depthImage, depthFormat, vk::ImageAspectFlagBits::eDepth);
	}

	void initVulkan() {
		createInstance();
		setupDebugMessenger();

		createSurface();
		pickPhysicalDevice();
		createLogicalDevice();
		createSwapChain();

		createImageViews();
		createDescriptorSetLayout();
		createGraphicsPipeline();
		createCommandPool();
		createDepthResources();

		createTextureImage();
		createTextureImageView();
		createTextureSampler();

		loadModel();
		createVertexBuffer();
		createIndexBuffer();
		createUniformBuffers();
		createCommandBuffers();

		createDescriptorPool();
		createDescriptorSets();

		createSyncObjects();
	}

	void mainLoop() {
		// keep the application running until either an error occurs or the
		// window is closed
		while (!glfwWindowShouldClose(window)) {
			glfwPollEvents();
			drawFrame();
		}

		device.waitIdle();
	}

	void cleanup() {
		cleanupSwapChain();
	}
};

int main() {
	try {
		HelloTriangleApplication app;
		app.run();
	} catch (const std::exception &e) {
		std::cerr << e.what() << std::endl;
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}