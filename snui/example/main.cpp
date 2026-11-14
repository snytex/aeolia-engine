// snUI example: a GLFW window rendered with Vulkan 1.3 dynamic rendering and
// the overlay drawn on top. Press Right Shift to open and close the overlay.
//
//   snui_example [--srgb] [--scale <factor>] [--capture <prefix>]
//
// --capture runs a short scripted session with a fixed time step, writes
// <prefix>_anim.ppm and <prefix>_open.ppm and exits (non-zero if the
// validation layers reported anything).

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <snui/snui.h>
#include <snui/snui_glfw.h>
#include <snui/snui_vulkan.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

namespace {

constexpr std::uint32_t kFramesInFlight = 2;

int g_validationMessages = 0;

void vk(VkResult result, const char* what) {
    if (result == VK_SUCCESS) return;
    std::fprintf(stderr, "%s failed: VkResult %d\n", what, static_cast<int>(result));
    std::exit(1);
}

VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT,
                                             VkDebugUtilsMessageTypeFlagsEXT,
                                             const VkDebugUtilsMessengerCallbackDataEXT* data, void*) {
    ++g_validationMessages;
    std::fprintf(stderr, "[vulkan] %s\n", data->pMessage);
    return VK_FALSE;
}

struct App {
    GLFWwindow* window = nullptr;
    VkInstance instance = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    std::uint32_t queueFamily = 0;
    VkQueue queue = VK_NULL_HANDLE;

    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    VkSurfaceFormatKHR surfaceFormat{};
    VkExtent2D extent{};
    std::vector<VkImage> images;
    std::vector<VkImageView> views;
    std::vector<VkSemaphore> renderFinished;  // one per swapchain image

    struct Frame {
        VkCommandPool pool = VK_NULL_HANDLE;
        VkCommandBuffer cmd = VK_NULL_HANDLE;
        VkSemaphore imageAvailable = VK_NULL_HANDLE;
        VkFence fence = VK_NULL_HANDLE;
    };
    Frame frames[kFramesInFlight];
    std::uint32_t frameIndex = 0;

    // Screenshot readback (capture mode only).
    VkBuffer readback = VK_NULL_HANDLE;
    VkDeviceMemory readbackMemory = VK_NULL_HANDLE;
    VkDeviceSize readbackSize = 0;

    void init(bool preferSrgb, bool fixedSize);
    void createSwapchain(bool preferSrgb);
    void destroySwapchain();
    void ensureReadback();
    void writeCapture(const std::string& path);
    void shutdown();
};

void App::init(bool preferSrgb, bool fixedSize) {
    if (!glfwInit() || !glfwVulkanSupported()) {
        std::fprintf(stderr, "GLFW with Vulkan support is required\n");
        std::exit(1);
    }
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    if (fixedSize) glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    window = glfwCreateWindow(1280, 720, "snUI example", nullptr, nullptr);

    // Instance, with the validation layer when it is installed.
    std::uint32_t layerCount = 0;
    vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
    std::vector<VkLayerProperties> layers(layerCount);
    vkEnumerateInstanceLayerProperties(&layerCount, layers.data());
    const char* validationLayer = "VK_LAYER_KHRONOS_validation";
    bool validation = std::any_of(layers.begin(), layers.end(), [&](const VkLayerProperties& l) {
        return std::strcmp(l.layerName, validationLayer) == 0;
    });

    std::uint32_t glfwExtensionCount = 0;
    const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
    std::vector<const char*> extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);
    if (validation) extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

    VkApplicationInfo appInfo{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    appInfo.pApplicationName = "snUI example";
    appInfo.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo instanceInfo{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    instanceInfo.pApplicationInfo = &appInfo;
    instanceInfo.enabledExtensionCount = static_cast<std::uint32_t>(extensions.size());
    instanceInfo.ppEnabledExtensionNames = extensions.data();
    if (validation) {
        instanceInfo.enabledLayerCount = 1;
        instanceInfo.ppEnabledLayerNames = &validationLayer;
    }
    vk(vkCreateInstance(&instanceInfo, nullptr, &instance), "vkCreateInstance");

    if (validation) {
        VkDebugUtilsMessengerCreateInfoEXT info{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        info.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                               VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        info.pfnUserCallback = debugCallback;
        auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
        if (create) create(instance, &info, nullptr, &messenger);
    }

    vk(glfwCreateWindowSurface(instance, window, nullptr, &surface), "glfwCreateWindowSurface");

    // First Vulkan 1.3 device with a queue that can render and present; discrete GPUs win.
    std::uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);
    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());
    for (VkPhysicalDevice candidate : devices) {
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(candidate, &props);
        if (props.apiVersion < VK_API_VERSION_1_3) continue;
        std::uint32_t familyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(candidate, &familyCount, nullptr);
        std::vector<VkQueueFamilyProperties> families(familyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(candidate, &familyCount, families.data());
        for (std::uint32_t i = 0; i < familyCount; ++i) {
            VkBool32 present = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(candidate, i, surface, &present);
            if (!(families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) || !present) continue;
            if (!physicalDevice || props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
                physicalDevice = candidate;
                queueFamily = i;
            }
            break;
        }
    }
    if (!physicalDevice) {
        std::fprintf(stderr, "No Vulkan 1.3 device that can present to the window\n");
        std::exit(1);
    }

    float priority = 1.0f;
    VkDeviceQueueCreateInfo queueInfo{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    queueInfo.queueFamilyIndex = queueFamily;
    queueInfo.queueCount = 1;
    queueInfo.pQueuePriorities = &priority;
    VkPhysicalDeviceVulkan13Features features13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    features13.dynamicRendering = VK_TRUE;
    const char* deviceExtensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    VkDeviceCreateInfo deviceInfo{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    deviceInfo.pNext = &features13;
    deviceInfo.queueCreateInfoCount = 1;
    deviceInfo.pQueueCreateInfos = &queueInfo;
    deviceInfo.enabledExtensionCount = 1;
    deviceInfo.ppEnabledExtensionNames = deviceExtensions;
    vk(vkCreateDevice(physicalDevice, &deviceInfo, nullptr, &device), "vkCreateDevice");
    vkGetDeviceQueue(device, queueFamily, 0, &queue);

    for (Frame& f : frames) {
        VkCommandPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        poolInfo.queueFamilyIndex = queueFamily;
        vk(vkCreateCommandPool(device, &poolInfo, nullptr, &f.pool), "vkCreateCommandPool");
        VkCommandBufferAllocateInfo cmdInfo{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cmdInfo.commandPool = f.pool;
        cmdInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cmdInfo.commandBufferCount = 1;
        vk(vkAllocateCommandBuffers(device, &cmdInfo, &f.cmd), "vkAllocateCommandBuffers");
        VkSemaphoreCreateInfo semaphoreInfo{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        vk(vkCreateSemaphore(device, &semaphoreInfo, nullptr, &f.imageAvailable), "vkCreateSemaphore");
        VkFenceCreateInfo fenceInfo{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        vk(vkCreateFence(device, &fenceInfo, nullptr, &f.fence), "vkCreateFence");
    }

    createSwapchain(preferSrgb);
}

void App::createSwapchain(bool preferSrgb) {
    VkSurfaceCapabilitiesKHR caps;
    vk(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &caps), "surface capabilities");

    std::uint32_t formatCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(formatCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, formats.data());
    surfaceFormat = formats[0];
    for (const VkSurfaceFormatKHR& f : formats) {
        bool srgb = f.format == VK_FORMAT_B8G8R8A8_SRGB || f.format == VK_FORMAT_R8G8B8A8_SRGB;
        bool unorm = f.format == VK_FORMAT_B8G8R8A8_UNORM || f.format == VK_FORMAT_R8G8B8A8_UNORM;
        if (f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR && (preferSrgb ? srgb : unorm)) {
            surfaceFormat = f;
            break;
        }
    }

    extent = caps.currentExtent;
    if (extent.width == UINT32_MAX) {
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        extent.width = std::clamp(static_cast<std::uint32_t>(w), caps.minImageExtent.width, caps.maxImageExtent.width);
        extent.height = std::clamp(static_cast<std::uint32_t>(h), caps.minImageExtent.height, caps.maxImageExtent.height);
    }

    VkSwapchainCreateInfoKHR info{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    info.surface = surface;
    info.minImageCount = caps.minImageCount + 1;
    if (caps.maxImageCount > 0) info.minImageCount = std::min(info.minImageCount, caps.maxImageCount);
    info.imageFormat = surfaceFormat.format;
    info.imageColorSpace = surfaceFormat.colorSpace;
    info.imageExtent = extent;
    info.imageArrayLayers = 1;
    info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
                      (caps.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
    info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    info.preTransform = caps.currentTransform;
    info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    info.clipped = VK_TRUE;
    vk(vkCreateSwapchainKHR(device, &info, nullptr, &swapchain), "vkCreateSwapchainKHR");

    std::uint32_t imageCount = 0;
    vkGetSwapchainImagesKHR(device, swapchain, &imageCount, nullptr);
    images.resize(imageCount);
    vkGetSwapchainImagesKHR(device, swapchain, &imageCount, images.data());
    views.resize(imageCount);
    renderFinished.resize(imageCount);
    for (std::uint32_t i = 0; i < imageCount; ++i) {
        VkImageViewCreateInfo viewInfo{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        viewInfo.image = images[i];
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = surfaceFormat.format;
        viewInfo.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        vk(vkCreateImageView(device, &viewInfo, nullptr, &views[i]), "vkCreateImageView");
        VkSemaphoreCreateInfo semaphoreInfo{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        vk(vkCreateSemaphore(device, &semaphoreInfo, nullptr, &renderFinished[i]), "vkCreateSemaphore");
    }
}

void App::destroySwapchain() {
    for (VkImageView view : views) vkDestroyImageView(device, view, nullptr);
    for (VkSemaphore semaphore : renderFinished) vkDestroySemaphore(device, semaphore, nullptr);
    views.clear();
    renderFinished.clear();
    vkDestroySwapchainKHR(device, swapchain, nullptr);
    swapchain = VK_NULL_HANDLE;
}

void App::ensureReadback() {
    VkDeviceSize needed = static_cast<VkDeviceSize>(extent.width) * extent.height * 4;
    if (readbackSize >= needed) return;
    if (readback) vkDestroyBuffer(device, readback, nullptr);
    if (readbackMemory) vkFreeMemory(device, readbackMemory, nullptr);

    VkBufferCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    info.size = needed;
    info.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    vk(vkCreateBuffer(device, &info, nullptr, &readback), "vkCreateBuffer");
    VkMemoryRequirements req;
    vkGetBufferMemoryRequirements(device, readback, &req);
    VkPhysicalDeviceMemoryProperties props;
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &props);
    VkMemoryPropertyFlags wanted = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    alloc.allocationSize = req.size;
    for (std::uint32_t i = 0; i < props.memoryTypeCount; ++i) {
        if ((req.memoryTypeBits & (1u << i)) && (props.memoryTypes[i].propertyFlags & wanted) == wanted) {
            alloc.memoryTypeIndex = i;
            break;
        }
    }
    vk(vkAllocateMemory(device, &alloc, nullptr, &readbackMemory), "vkAllocateMemory");
    vk(vkBindBufferMemory(device, readback, readbackMemory, 0), "vkBindBufferMemory");
    readbackSize = needed;
}

void App::writeCapture(const std::string& path) {
    void* mapped = nullptr;
    vk(vkMapMemory(device, readbackMemory, 0, VK_WHOLE_SIZE, 0, &mapped), "vkMapMemory");
    const auto* src = static_cast<const unsigned char*>(mapped);
    bool bgr = surfaceFormat.format == VK_FORMAT_B8G8R8A8_UNORM || surfaceFormat.format == VK_FORMAT_B8G8R8A8_SRGB;
    std::ofstream out(path, std::ios::binary);
    out << "P6\n" << extent.width << ' ' << extent.height << "\n255\n";
    std::vector<char> row(static_cast<std::size_t>(extent.width) * 3);
    for (std::uint32_t y = 0; y < extent.height; ++y) {
        for (std::uint32_t x = 0; x < extent.width; ++x) {
            const unsigned char* p = src + (static_cast<std::size_t>(y) * extent.width + x) * 4;
            row[x * 3 + 0] = static_cast<char>(p[bgr ? 2 : 0]);
            row[x * 3 + 1] = static_cast<char>(p[1]);
            row[x * 3 + 2] = static_cast<char>(p[bgr ? 0 : 2]);
        }
        out.write(row.data(), static_cast<std::streamsize>(row.size()));
    }
    vkUnmapMemory(device, readbackMemory);
    std::printf("wrote %s (%ux%u)\n", path.c_str(), extent.width, extent.height);
}

void App::shutdown() {
    vkDeviceWaitIdle(device);
    if (readback) vkDestroyBuffer(device, readback, nullptr);
    if (readbackMemory) vkFreeMemory(device, readbackMemory, nullptr);
    destroySwapchain();
    for (Frame& f : frames) {
        vkDestroyFence(device, f.fence, nullptr);
        vkDestroySemaphore(device, f.imageAvailable, nullptr);
        vkDestroyCommandPool(device, f.pool, nullptr);
    }
    vkDestroyDevice(device, nullptr);
    vkDestroySurfaceKHR(instance, surface, nullptr);
    if (messenger) {
        auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));
        if (destroy) destroy(instance, messenger, nullptr);
    }
    vkDestroyInstance(instance, nullptr);
    glfwDestroyWindow(window);
    glfwTerminate();
}

void transition(VkCommandBuffer cmd, VkImage image, VkImageLayout from, VkImageLayout to,
                VkAccessFlags srcAccess, VkAccessFlags dstAccess, VkPipelineStageFlags srcStage,
                VkPipelineStageFlags dstStage) {
    VkImageMemoryBarrier barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    barrier.oldLayout = from;
    barrier.newLayout = to;
    barrier.srcAccessMask = srcAccess;
    barrier.dstAccessMask = dstAccess;
    barrier.srcQueueFamilyIndex = barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    vkCmdPipelineBarrier(cmd, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
}

// ---- The interface ----------------------------------------------------------

struct DemoState {
    // Simulation clock; drives the background animation in main().
    float timeScale = 1.0f;
    bool paused = false;
    bool stepFrame = false;
    float frameMs = 0;  // smoothed frame time
    bool quit = false;

    float colliderOpacity = 0.6f;
    int colliderLineWidth = 2;
    float gravity = 9.81f;
    int substeps = 4;
    int animationMs = 250;
    int logLevel = 1;
    int antiAliasing = 2;
    float renderScale = 1.0f;
    float exposure = 1.0f;
    int fpsLimit = 144;
    float fov = 75.0f;
    float cameraSpeed = 5.0f;
    int screenshotMode = 0;
    snui::Key screenshotKey = snui::Key::F2;
    snui::Key reloadShadersKey = snui::Key::F5;
    std::string search;
    std::string sceneName;
    std::string savedLayout;
};

template <std::size_t N>
void toggles(snui::Context& ui, const char* const (&names)[N], bool (&values)[N]) {
    for (std::size_t i = 0; i < N; ++i) ui.toggle(names[i], &values[i]);
}

void buildInterface(snui::Context& ui, DemoState& s) {
    if (ui.beginPanel("Engine")) {
        static bool hotReload = true, validation = true;
        ui.columns(2);
        ui.inputText("Search", &s.search);
        ui.toggle("Hot Reload", &hotReload);
        ui.toggle("Validation Layers", &validation);
        ui.cycle("Log Level", &s.logLevel, {"Trace", "Info", "Warn", "Error"});
        if (ui.slider("Animations", &s.animationMs, 0, 1000, "Animations %dms"))
            ui.style().animTime = static_cast<float>(s.animationMs) / 1000.0f;
        if (ui.button("Sort Interface")) ui.resetLayout();
        ui.columns(2);
        if (ui.button("Save Layout")) s.savedLayout = ui.saveLayout();
        if (ui.button("Load Layout") && !s.savedLayout.empty()) ui.loadLayout(s.savedLayout);
        if (ui.button("Quit")) s.quit = true;
        ui.endPanel();
    }

    if (ui.beginPanel("Renderer")) {
        static const char* const names[] = {"Wireframe", "Frustum Culling", "Occlusion Culling", "Shadows",
                                            "Ambient Occlusion", "Bloom", "Motion Blur", "Tonemapping"};
        static bool values[std::size(names)] = {false, true, true, true, false, true, false, true};
        toggles(ui, names, values);
        ui.cycle("Anti-Aliasing", &s.antiAliasing, {"Off", "FXAA", "TAA", "MSAA 4x"});
        ui.slider("Render Scale", &s.renderScale, 0.25f, 2.0f, "Render Scale %.2fx");
        ui.slider("Exposure", &s.exposure, 0.1f, 4.0f, "Exposure %.1f");
        if (ui.button("Reload Shaders")) std::puts("reload shaders");
        ui.endPanel();
    }

    if (ui.beginPanel("Debug Draw")) {
        static const char* const names[] = {"Bounding Boxes", "Entity Names", "Grid", "Light Volumes",
                                            "Nav Mesh", "Normals", "Overdraw", "Physics Sleep State",
                                            "Skeletons", "Sound Emitters", "Spawn Points", "Trigger Zones",
                                            "World Axes"};
        static bool values[std::size(names)] = {true, false, true, false, false, false, false, false, true};
        toggles(ui, names, values);
        ui.endPanel();
    }

    if (ui.beginPanel("Physics")) {
        static bool simulate = true, colliders = true, staticBodies = false, triggers = true, contacts = false;
        static bool ccd = true, sleeping = true, interpolate = true;
        ui.toggle("Simulate", &simulate);
        ui.toggle("Show Colliders", &colliders, snui::Options);
        if (ui.beginOptions()) {
            ui.toggle("Static Bodies", &staticBodies);
            ui.toggle("Triggers", &triggers);
            ui.toggle("Contact Points", &contacts);
            ui.slider("Opacity", &s.colliderOpacity, 0.0f, 1.0f, "Opacity %.2f");
            ui.slider("Line Width", &s.colliderLineWidth, 1, 8, "Line Width %dpx");
            ui.endOptions();
        }
        ui.toggle("Continuous Collision", &ccd);
        ui.toggle("Allow Sleeping", &sleeping);
        ui.toggle("Interpolate", &interpolate);
        ui.slider("Gravity", &s.gravity, 0.0f, 30.0f, "Gravity %.2f");
        ui.slider("Substeps", &s.substeps, 1, 16, "%d Substeps");
        ui.endPanel();
    }

    if (ui.beginPanel("Time")) {
        static bool fixedStep = true;
        ui.columns(2);
        ui.slider("Time Scale", &s.timeScale, 0.1f, 3.0f, "Time %.1fx");
        ui.toggle("Paused", &s.paused);
        ui.columns(2);
        if (ui.button("Step Frame")) s.stepFrame = true;
        if (ui.button("Reset")) s.timeScale = 1.0f;
        ui.toggle("Fixed Timestep", &fixedStep);
        ui.slider("FPS Limit", &s.fpsLimit, 30, 360, "%d FPS Limit");
        ui.endPanel();
    }

    if (ui.beginPanel("Camera")) {
        static bool freeFly = false, invertY = false;
        ui.toggle("Free Fly", &freeFly);
        ui.toggle("Invert Y", &invertY);
        ui.slider("Field of View", &s.fov, 30.0f, 120.0f, "FOV %.0f");
        ui.slider("Fly Speed", &s.cameraSpeed, 0.5f, 50.0f, "Fly Speed %.1f m/s");
        if (ui.button("Reset Camera")) {
            s.fov = 75.0f;
            s.cameraSpeed = 5.0f;
        }
        ui.endPanel();
    }

    if (ui.beginPanel("Keybinds")) {
        snui::Key menuKey = ui.toggleKey();
        if (ui.keybind("Menu", &menuKey) && menuKey != snui::Key::None) ui.setToggleKey(menuKey);
        ui.keybind("Screenshot", &s.screenshotKey);
        ui.cycle("Mode", &s.screenshotMode, {"Save", "Copy", "Save & copy"});
        ui.keybind("Reload Shaders", &s.reloadShadersKey);
        ui.endPanel();
    }

    if (ui.beginPanel("Scene")) {
        char stats[64];
        std::snprintf(stats, sizeof(stats), "%.1f ms  (%.0f FPS)", s.frameMs,
                      s.frameMs > 0 ? 1000.0f / s.frameMs : 0.0f);
        ui.label(stats, true);
        ui.inputText("Scene Name", &s.sceneName);
        ui.columns(2);
        if (ui.button("Load")) std::printf("load scene '%s'\n", s.sceneName.c_str());
        if (ui.button("Save")) std::printf("save scene '%s'\n", s.sceneName.c_str());
        if (ui.button("Respawn Player")) std::puts("respawn player");
        ui.endPanel();
    }

    if (ui.keyPressed(s.screenshotKey)) std::puts("screenshot key pressed");
    if (ui.keyPressed(s.reloadShadersKey)) std::puts("reload shaders");
}

// Scripted input for --capture; returns the file to write this frame, if any.
const char* captureScript(snui::Context& ui, int frame) {
    // "Show Colliders" is the second row of the fourth auto-arranged panel.
    const float panelW = 212, gap = 8, titleH = 28, rowH = 25;
    const float panelX = gap + 3 * (panelW + gap), rowY = gap + titleH + rowH + 12;
    switch (frame) {
    case 2: ui.setOpen(true); break;
    case 9: return "_anim.ppm";
    case 40: ui.onMouseMove(panelX + panelW - 9, rowY); break;
    case 41: ui.onMouseButton(0, true); break;
    case 42: ui.onMouseButton(0, false); break;
    case 50: ui.onMouseMove(panelX + panelW + gap + 70, rowY + titleH + rowH * 3); break;  // popup's "Opacity" slider
    case 51: ui.onMouseButton(0, true); break;
    case 52: ui.onMouseButton(0, false); break;
    case 55: ui.onMouseMove(gap + 60, gap + titleH + rowH * 2 + 12); break;  // hover "Log Level"
    case 90: return "_open.ppm";
    default: break;
    }
    return nullptr;
}

}  // namespace

int main(int argc, char** argv) {
    bool preferSrgb = false;
    float scale = 1.0f;
    std::string capturePrefix;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--srgb") {
            preferSrgb = true;
        } else if (arg == "--scale" && i + 1 < argc) {
            scale = static_cast<float>(std::atof(argv[++i]));
        } else if (arg == "--capture" && i + 1 < argc) {
            capturePrefix = argv[++i];
        } else {
            std::fprintf(stderr, "usage: %s [--srgb] [--scale <factor>] [--capture <prefix>]\n", argv[0]);
            return 2;
        }
    }
    bool capturing = !capturePrefix.empty();

    App app;
    app.init(preferSrgb, capturing);

    // ---- snUI setup ---------------------------------------------------------
    snui::Config config;
    config.scale = scale;
    snui::Context ui(config);
    ui.setToggleKey(snui::Key::RightShift);

    snui::VulkanInitInfo initInfo;
    initInfo.physicalDevice = app.physicalDevice;
    initInfo.device = app.device;
    initInfo.queue = app.queue;
    initInfo.queueFamily = app.queueFamily;
    initInfo.colorFormat = app.surfaceFormat.format;
    initInfo.framesInFlight = kFramesInFlight;
    auto renderer = std::make_unique<snui::VulkanRenderer>(initInfo, ui);

    if (!capturing) snui::glfw::install(ui, app.window);
    // -------------------------------------------------------------------------

    DemoState state;
    double lastTime = glfwGetTime();
    float hue = 0;
    int frameNumber = 0;
    bool done = false;

    while (!done && !glfwWindowShouldClose(app.window) && !state.quit) {
        glfwPollEvents();

        int fbWidth, fbHeight;
        glfwGetFramebufferSize(app.window, &fbWidth, &fbHeight);
        if (fbWidth == 0 || fbHeight == 0) {
            glfwWaitEvents();
            continue;
        }

        double now = glfwGetTime();
        float dt = capturing ? 1.0f / 60.0f : static_cast<float>(now - lastTime);
        lastTime = now;

        // The "application": a slowly shifting background driven by the Time panel.
        float simDt = state.paused ? (state.stepFrame ? 1.0f / 60.0f : 0.0f) : dt * state.timeScale;
        state.stepFrame = false;
        hue += simDt * 0.15f;
        state.frameMs = state.frameMs > 0 ? state.frameMs + (dt * 1000.0f - state.frameMs) * 0.05f : dt * 1000.0f;
        float clear[3];
        for (int i = 0; i < 3; ++i)
            clear[i] = 0.10f + 0.07f * std::sin(hue + 2.094f * static_cast<float>(i));

        const char* captureSuffix = capturing ? captureScript(ui, frameNumber) : nullptr;

        // ---- snUI frame ------------------------------------------------------
        if (capturing)
            ui.beginFrame(static_cast<float>(app.extent.width), static_cast<float>(app.extent.height), dt);
        else
            snui::glfw::beginFrame(ui, app.window);
        buildInterface(ui, state);
        ui.endFrame();
        // ----------------------------------------------------------------------

        App::Frame& frame = app.frames[app.frameIndex];
        vkWaitForFences(app.device, 1, &frame.fence, VK_TRUE, UINT64_MAX);

        std::uint32_t imageIndex = 0;
        VkResult acquired = vkAcquireNextImageKHR(app.device, app.swapchain, UINT64_MAX, frame.imageAvailable,
                                                  VK_NULL_HANDLE, &imageIndex);
        if (acquired == VK_ERROR_OUT_OF_DATE_KHR) {
            vkDeviceWaitIdle(app.device);
            app.destroySwapchain();
            app.createSwapchain(preferSrgb);
            continue;
        }
        if (acquired != VK_SUBOPTIMAL_KHR) vk(acquired, "vkAcquireNextImageKHR");

        vkResetFences(app.device, 1, &frame.fence);
        vk(vkResetCommandPool(app.device, frame.pool, 0), "vkResetCommandPool");
        VkCommandBuffer cmd = frame.cmd;
        VkCommandBufferBeginInfo beginInfo{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        vk(vkBeginCommandBuffer(cmd, &beginInfo), "vkBeginCommandBuffer");

        transition(cmd, app.images[imageIndex], VK_IMAGE_LAYOUT_UNDEFINED,
                   VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
                   VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);

        VkRenderingAttachmentInfo color{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        color.imageView = app.views[imageIndex];
        color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        color.clearValue.color = {{clear[0], clear[1], clear[2], 1.0f}};
        VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
        rendering.renderArea = {{0, 0}, app.extent};
        rendering.layerCount = 1;
        rendering.colorAttachmentCount = 1;
        rendering.pColorAttachments = &color;
        vkCmdBeginRendering(cmd, &rendering);

        // ... the application's own draws would go here ...

        renderer->render(cmd);  // snUI, on top of everything else

        vkCmdEndRendering(cmd);

        VkImageLayout layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        VkAccessFlags access = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        VkPipelineStageFlags stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        if (captureSuffix) {
            app.ensureReadback();
            transition(cmd, app.images[imageIndex], layout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, access,
                       VK_ACCESS_TRANSFER_READ_BIT, stage, VK_PIPELINE_STAGE_TRANSFER_BIT);
            VkBufferImageCopy region{};
            region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
            region.imageExtent = {app.extent.width, app.extent.height, 1};
            vkCmdCopyImageToBuffer(cmd, app.images[imageIndex], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                   app.readback, 1, &region);
            layout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
            access = VK_ACCESS_TRANSFER_READ_BIT;
            stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        }
        transition(cmd, app.images[imageIndex], layout, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, access, 0, stage,
                   VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);
        vk(vkEndCommandBuffer(cmd), "vkEndCommandBuffer");

        VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submit.waitSemaphoreCount = 1;
        submit.pWaitSemaphores = &frame.imageAvailable;
        submit.pWaitDstStageMask = &waitStage;
        submit.commandBufferCount = 1;
        submit.pCommandBuffers = &cmd;
        submit.signalSemaphoreCount = 1;
        submit.pSignalSemaphores = &app.renderFinished[imageIndex];
        vk(vkQueueSubmit(app.queue, 1, &submit, frame.fence), "vkQueueSubmit");

        if (captureSuffix) {
            vkWaitForFences(app.device, 1, &frame.fence, VK_TRUE, UINT64_MAX);
            app.writeCapture(capturePrefix + captureSuffix);
            done = std::strcmp(captureSuffix, "_open.ppm") == 0;
        }

        VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
        present.waitSemaphoreCount = 1;
        present.pWaitSemaphores = &app.renderFinished[imageIndex];
        present.swapchainCount = 1;
        present.pSwapchains = &app.swapchain;
        present.pImageIndices = &imageIndex;
        VkResult presented = vkQueuePresentKHR(app.queue, &present);
        if (presented == VK_ERROR_OUT_OF_DATE_KHR || presented == VK_SUBOPTIMAL_KHR) {
            vkDeviceWaitIdle(app.device);
            app.destroySwapchain();
            app.createSwapchain(preferSrgb);
        } else {
            vk(presented, "vkQueuePresentKHR");
        }

        app.frameIndex = (app.frameIndex + 1) % kFramesInFlight;
        ++frameNumber;
    }

    vkDeviceWaitIdle(app.device);
    snui::glfw::uninstall(app.window);
    renderer.reset();
    app.shutdown();

    if (g_validationMessages > 0) std::fprintf(stderr, "%d validation message(s)\n", g_validationMessages);
    return capturing && g_validationMessages > 0 ? 1 : 0;
}
