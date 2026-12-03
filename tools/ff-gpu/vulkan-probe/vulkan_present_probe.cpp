#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef VK_USE_PLATFORM_WIN32_KHR
#define VK_USE_PLATFORM_WIN32_KHR
#endif

#include <windows.h>
#include <vulkan/vulkan.h>

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace {

constexpr wchar_t kWindowClassName[] = L"FFGpuVulkanPresentProbeWindow";
constexpr std::uint32_t kWindowWidth = 800;
constexpr std::uint32_t kWindowHeight = 600;
constexpr DWORD kWindowDisplayMs = 1200;

struct PresentResult {
    bool success = false;
    std::string requested_luid;
    std::string device_name;
    std::string vendor;
    std::uint32_t vendor_id = 0;
    std::uint32_t device_id = 0;
    std::uint32_t graphics_queue_family = UINT32_MAX;
    std::uint32_t present_queue_family = UINT32_MAX;
    std::uint32_t swapchain_image_count = 0;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::int32_t image_format = 0;
    std::string clear_method;
    std::int32_t vk_result = VK_SUCCESS;
    bool surface_created = false;
    bool swapchain_created = false;
    bool frame_submitted = false;
    bool frame_presented = false;
    std::string error;
};

std::string json_escape(std::string_view input) {
    std::ostringstream output;
    for (const unsigned char ch : input) {
        switch (ch) {
        case '"': output << "\\\""; break;
        case '\\': output << "\\\\"; break;
        case '\b': output << "\\b"; break;
        case '\f': output << "\\f"; break;
        case '\n': output << "\\n"; break;
        case '\r': output << "\\r"; break;
        case '\t': output << "\\t"; break;
        default:
            if (ch < 0x20) {
                output << "\\u" << std::hex << std::setw(4)
                       << std::setfill('0') << static_cast<unsigned int>(ch)
                       << std::dec;
            } else {
                output << static_cast<char>(ch);
            }
        }
    }
    return output.str();
}

bool parse_hex_u32(std::string_view text, std::uint32_t& value) {
    if (text.size() >= 2 && text[0] == '0' &&
        (text[1] == 'x' || text[1] == 'X')) text.remove_prefix(2);
    if (text.empty() || text.size() > 8) return false;
    std::uint32_t parsed = 0;
    const auto result = std::from_chars(
        text.data(), text.data() + text.size(), parsed, 16);
    if (result.ec != std::errc{} ||
        result.ptr != text.data() + text.size()) return false;
    value = parsed;
    return true;
}

bool normalize_luid(std::string_view text, std::string& value) {
    const auto colon = text.find(':');
    if (colon == std::string_view::npos ||
        text.find(':', colon + 1) != std::string_view::npos) return false;
    std::uint32_t high = 0, low = 0;
    if (!parse_hex_u32(text.substr(0, colon), high) ||
        !parse_hex_u32(text.substr(colon + 1), low)) return false;
    std::ostringstream stream;
    stream << "0x" << std::uppercase << std::hex << std::setfill('0')
           << std::setw(8) << high << ":0x" << std::setw(8) << low;
    value = stream.str();
    return true;
}

std::string vendor_name(std::uint32_t vendor_id) {
    switch (vendor_id) {
    case 0x10DE: return "NVIDIA";
    case 0x1002:
    case 0x1022: return "AMD";
    case 0x8086: return "Intel";
    case 0x1414: return "Microsoft";
    default: return "Other";
    }
}

std::string luid_string(const std::uint8_t* bytes) {
    LUID luid{};
    static_assert(sizeof(luid) == VK_LUID_SIZE);
    std::memcpy(&luid, bytes, VK_LUID_SIZE);
    std::ostringstream stream;
    stream << "0x" << std::uppercase << std::hex << std::setfill('0')
           << std::setw(8) << static_cast<std::uint32_t>(luid.HighPart)
           << ":0x" << std::setw(8) << luid.LowPart;
    return stream.str();
}

LRESULT CALLBACK window_proc(HWND window, UINT message,
                             WPARAM wparam, LPARAM lparam) {
    return DefWindowProcW(window, message, wparam, lparam);
}

struct Cleanup {
    VkInstance instance = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    VkRenderPass render_pass = VK_NULL_HANDLE;
    VkImageView image_view = VK_NULL_HANDLE;
    VkFramebuffer framebuffer = VK_NULL_HANDLE;
    VkCommandPool command_pool = VK_NULL_HANDLE;
    VkSemaphore acquired = VK_NULL_HANDLE;
    VkSemaphore rendered = VK_NULL_HANDLE;
    VkFence submitted = VK_NULL_HANDLE;
    HWND window = nullptr;
    HINSTANCE module = nullptr;
    bool owns_window_class = false;

    ~Cleanup() {
        if (device != VK_NULL_HANDLE) {
            vkDeviceWaitIdle(device);
            if (submitted != VK_NULL_HANDLE) vkDestroyFence(device, submitted, nullptr);
            if (acquired != VK_NULL_HANDLE) vkDestroySemaphore(device, acquired, nullptr);
            if (rendered != VK_NULL_HANDLE) vkDestroySemaphore(device, rendered, nullptr);
            if (framebuffer != VK_NULL_HANDLE) vkDestroyFramebuffer(device, framebuffer, nullptr);
            if (image_view != VK_NULL_HANDLE) vkDestroyImageView(device, image_view, nullptr);
            if (render_pass != VK_NULL_HANDLE) vkDestroyRenderPass(device, render_pass, nullptr);
            if (command_pool != VK_NULL_HANDLE) vkDestroyCommandPool(device, command_pool, nullptr);
            if (swapchain != VK_NULL_HANDLE) vkDestroySwapchainKHR(device, swapchain, nullptr);
            vkDestroyDevice(device, nullptr);
        }
        if (surface != VK_NULL_HANDLE && instance != VK_NULL_HANDLE) {
            vkDestroySurfaceKHR(instance, surface, nullptr);
        }
        if (window != nullptr) DestroyWindow(window);
        if (owns_window_class && module != nullptr) {
            UnregisterClassW(kWindowClassName, module);
        }
        if (instance != VK_NULL_HANDLE) vkDestroyInstance(instance, nullptr);
    }
};

bool has_instance_extension(const char* name) {
    std::uint32_t count = 0;
    if (vkEnumerateInstanceExtensionProperties(nullptr, &count, nullptr) != VK_SUCCESS) return false;
    std::vector<VkExtensionProperties> extensions(count);
    if (vkEnumerateInstanceExtensionProperties(nullptr, &count,
                                                extensions.data()) != VK_SUCCESS) return false;
    return std::any_of(extensions.begin(), extensions.end(),
        [name](const VkExtensionProperties& extension) {
            return std::strcmp(extension.extensionName, name) == 0;
        });
}

bool has_device_extension(VkPhysicalDevice physical_device, const char* name) {
    std::uint32_t count = 0;
    if (vkEnumerateDeviceExtensionProperties(
            physical_device, nullptr, &count, nullptr) != VK_SUCCESS) return false;
    std::vector<VkExtensionProperties> extensions(count);
    if (vkEnumerateDeviceExtensionProperties(
            physical_device, nullptr, &count, extensions.data()) != VK_SUCCESS) return false;
    return std::any_of(extensions.begin(), extensions.end(),
        [name](const VkExtensionProperties& extension) {
            return std::strcmp(extension.extensionName, name) == 0;
        });
}

PresentResult present_on_luid(const std::string& requested_luid) {
    PresentResult report;
    report.requested_luid = requested_luid;
    Cleanup cleanup;
    auto fail = [&report](const std::string& message,
                          VkResult result = VK_SUCCESS) {
        report.error = message;
        report.vk_result = static_cast<std::int32_t>(result);
        return report;
    };

    std::uint32_t loader_version = VK_API_VERSION_1_0;
    const auto enumerate_version =
        reinterpret_cast<PFN_vkEnumerateInstanceVersion>(
            vkGetInstanceProcAddr(VK_NULL_HANDLE, "vkEnumerateInstanceVersion"));
    if (enumerate_version == nullptr ||
        enumerate_version(&loader_version) != VK_SUCCESS ||
        loader_version < VK_API_VERSION_1_1) {
        return fail("A Vulkan 1.1-capable loader is required for LUID-based selection.");
    }
    if (!has_instance_extension(VK_KHR_SURFACE_EXTENSION_NAME) ||
        !has_instance_extension(VK_KHR_WIN32_SURFACE_EXTENSION_NAME)) {
        return fail("The Vulkan loader does not expose VK_KHR_surface and VK_KHR_win32_surface.");
    }

    cleanup.module = GetModuleHandleW(nullptr);
    WNDCLASSEXW window_class{};
    window_class.cbSize = sizeof(window_class);
    window_class.style = CS_HREDRAW | CS_VREDRAW;
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = cleanup.module;
    window_class.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    window_class.lpszClassName = kWindowClassName;
    if (RegisterClassExW(&window_class) != 0) {
        cleanup.owns_window_class = true;
    } else if (GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return fail("RegisterClassExW failed for the Vulkan presentation window.");
    }

    RECT window_rect{0, 0, static_cast<LONG>(kWindowWidth),
                     static_cast<LONG>(kWindowHeight)};
    if (!AdjustWindowRect(&window_rect, WS_OVERLAPPEDWINDOW, FALSE)) {
        return fail("AdjustWindowRect failed.");
    }
    cleanup.window = CreateWindowExW(
        0, kWindowClassName, L"FF-GPU Vulkan Present Probe",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
        window_rect.right - window_rect.left,
        window_rect.bottom - window_rect.top,
        nullptr, nullptr, cleanup.module, nullptr);
    if (cleanup.window == nullptr) {
        return fail("CreateWindowExW failed for the Vulkan presentation window.");
    }
    ShowWindow(cleanup.window, SW_SHOW);
    UpdateWindow(cleanup.window);

    const char* instance_extensions[] = {
        VK_KHR_SURFACE_EXTENSION_NAME,
        VK_KHR_WIN32_SURFACE_EXTENSION_NAME
    };
    VkApplicationInfo application{};
    application.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    application.pApplicationName = "FF-GPU Vulkan Present Probe";
    application.applicationVersion = VK_MAKE_API_VERSION(0, 0, 1, 0);
    application.pEngineName = "FF-GPU Runtime";
    application.engineVersion = VK_MAKE_API_VERSION(0, 0, 1, 0);
    application.apiVersion = VK_API_VERSION_1_1;
    VkInstanceCreateInfo instance_info{};
    instance_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instance_info.pApplicationInfo = &application;
    instance_info.enabledExtensionCount = 2;
    instance_info.ppEnabledExtensionNames = instance_extensions;
    VkResult result = vkCreateInstance(&instance_info, nullptr, &cleanup.instance);
    if (result != VK_SUCCESS) return fail("vkCreateInstance failed.", result);

    VkWin32SurfaceCreateInfoKHR surface_info{};
    surface_info.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
    surface_info.hinstance = cleanup.module;
    surface_info.hwnd = cleanup.window;
    result = vkCreateWin32SurfaceKHR(cleanup.instance, &surface_info,
                                     nullptr, &cleanup.surface);
    if (result != VK_SUCCESS) return fail("vkCreateWin32SurfaceKHR failed.", result);
    report.surface_created = true;

    std::uint32_t physical_count = 0;
    result = vkEnumeratePhysicalDevices(cleanup.instance, &physical_count, nullptr);
    if (result != VK_SUCCESS || physical_count == 0) {
        return fail("No Vulkan physical devices are available.", result);
    }
    std::vector<VkPhysicalDevice> physical_devices(physical_count);
    result = vkEnumeratePhysicalDevices(cleanup.instance, &physical_count,
                                         physical_devices.data());
    if (result != VK_SUCCESS) return fail("vkEnumeratePhysicalDevices failed.", result);
    physical_devices.resize(physical_count);

    VkPhysicalDevice selected = VK_NULL_HANDLE;
    std::uint32_t selected_count = 0;
    for (const VkPhysicalDevice physical_device : physical_devices) {
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(physical_device, &properties);
        if (properties.apiVersion < VK_API_VERSION_1_1) continue;
        VkPhysicalDeviceIDProperties id_properties{};
        id_properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES;
        VkPhysicalDeviceProperties2 properties2{};
        properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
        properties2.pNext = &id_properties;
        vkGetPhysicalDeviceProperties2(physical_device, &properties2);
        if (id_properties.deviceLUIDValid != VK_TRUE ||
            luid_string(id_properties.deviceLUID) != requested_luid) continue;

        selected = physical_device;
        ++selected_count;
        report.device_name = properties.deviceName;
        report.vendor_id = properties.vendorID;
        report.device_id = properties.deviceID;
        report.vendor = vendor_name(properties.vendorID);
    }
    if (selected_count != 1 || selected == VK_NULL_HANDLE) {
        return fail(selected_count == 0
            ? "No Vulkan device exposes the requested valid Windows LUID."
            : "The requested LUID matches multiple Vulkan devices; selection is ambiguous.");
    }
    if (!has_device_extension(selected, VK_KHR_SWAPCHAIN_EXTENSION_NAME)) {
        return fail("The selected Vulkan device does not expose VK_KHR_swapchain.");
    }

    std::uint32_t queue_count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(selected, &queue_count, nullptr);
    std::vector<VkQueueFamilyProperties> queue_properties(queue_count);
    vkGetPhysicalDeviceQueueFamilyProperties(selected, &queue_count,
                                               queue_properties.data());
    std::uint32_t graphics_family = UINT32_MAX;
    std::uint32_t present_family = UINT32_MAX;
    for (std::uint32_t index = 0; index < queue_count; ++index) {
        if (queue_properties[index].queueCount == 0) continue;
        VkBool32 supports_present = VK_FALSE;
        result = vkGetPhysicalDeviceSurfaceSupportKHR(
            selected, index, cleanup.surface, &supports_present);
        if (result != VK_SUCCESS) {
            return fail("vkGetPhysicalDeviceSurfaceSupportKHR failed.", result);
        }
        const bool supports_graphics =
            (queue_properties[index].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0;
        if (supports_graphics && graphics_family == UINT32_MAX) graphics_family = index;
        if (supports_graphics && supports_present == VK_TRUE) {
            graphics_family = index;
            present_family = index;
            break;
        }
        if (supports_present == VK_TRUE && present_family == UINT32_MAX) {
            present_family = index;
        }
    }
    if (graphics_family == UINT32_MAX || present_family == UINT32_MAX) {
        return fail("The selected GPU has no usable graphics queue and/or present-capable queue for this window.");
    }
    report.graphics_queue_family = graphics_family;
    report.present_queue_family = present_family;

    VkSurfaceCapabilitiesKHR capabilities{};
    result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
        selected, cleanup.surface, &capabilities);
    if (result != VK_SUCCESS) return fail("Surface capability query failed.", result);
    const bool supports_transfer_destination =
        (capabilities.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT) != 0;
    const bool supports_color_attachment =
        (capabilities.supportedUsageFlags & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT) != 0;

    std::uint32_t format_count = 0;
    result = vkGetPhysicalDeviceSurfaceFormatsKHR(
        selected, cleanup.surface, &format_count, nullptr);
    if (result != VK_SUCCESS || format_count == 0) {
        return fail("No compatible Vulkan surface formats were reported.", result);
    }
    std::vector<VkSurfaceFormatKHR> formats(format_count);
    result = vkGetPhysicalDeviceSurfaceFormatsKHR(
        selected, cleanup.surface, &format_count, formats.data());
    if (result != VK_SUCCESS) return fail("Surface-format enumeration failed.", result);
    formats.resize(format_count);
    VkSurfaceFormatKHR chosen_format = formats.front();
    for (const auto& format : formats) {
        if (format.format == VK_FORMAT_B8G8R8A8_UNORM ||
            format.format == VK_FORMAT_R8G8B8A8_UNORM) {
            chosen_format = format;
            break;
        }
    }
    if (chosen_format.format == VK_FORMAT_UNDEFINED) {
        chosen_format.format = VK_FORMAT_B8G8R8A8_UNORM;
    }
    report.image_format = static_cast<std::int32_t>(chosen_format.format);

    // Prefer the simple transfer clear. If the surface cannot use transfer
    // destinations, fall back to a render pass only when both the surface and
    // the selected swapchain format support color-attachment usage.
    const bool use_transfer_clear = supports_transfer_destination;
    VkImageUsageFlags swapchain_usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    if (use_transfer_clear) {
        report.clear_method = "transfer_clear";
    } else {
        if (!supports_color_attachment) {
            return fail("The surface supports neither transfer-destination nor color-attachment swapchain images.");
        }
        VkFormatProperties format_properties{};
        vkGetPhysicalDeviceFormatProperties(selected, chosen_format.format,
                                             &format_properties);
        if ((format_properties.optimalTilingFeatures &
             VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT) == 0) {
            return fail("The selected surface format does not support optimal-tiling color attachments.");
        }
        swapchain_usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        report.clear_method = "color_attachment_render_pass";
    }

    std::uint32_t mode_count = 0;
    result = vkGetPhysicalDeviceSurfacePresentModesKHR(
        selected, cleanup.surface, &mode_count, nullptr);
    if (result != VK_SUCCESS || mode_count == 0) {
        return fail("No Vulkan presentation modes were reported.", result);
    }
    std::vector<VkPresentModeKHR> modes(mode_count);
    result = vkGetPhysicalDeviceSurfacePresentModesKHR(
        selected, cleanup.surface, &mode_count, modes.data());
    if (result != VK_SUCCESS) return fail("Present-mode enumeration failed.", result);
    if (std::find(modes.begin(), modes.end(), VK_PRESENT_MODE_FIFO_KHR) == modes.end()) {
        return fail("The surface does not report the required FIFO present mode.");
    }

    VkExtent2D extent = capabilities.currentExtent;
    if (extent.width == std::numeric_limits<std::uint32_t>::max()) {
        RECT client{};
        if (!GetClientRect(cleanup.window, &client)) {
            return fail("GetClientRect failed while selecting swapchain extent.");
        }
        const auto requested_width = static_cast<std::uint32_t>(
            std::max<LONG>(1, client.right - client.left));
        const auto requested_height = static_cast<std::uint32_t>(
            std::max<LONG>(1, client.bottom - client.top));
        extent.width = std::clamp(requested_width,
                                  capabilities.minImageExtent.width,
                                  capabilities.maxImageExtent.width);
        extent.height = std::clamp(requested_height,
                                   capabilities.minImageExtent.height,
                                   capabilities.maxImageExtent.height);
    }
    if (extent.width == 0 || extent.height == 0) {
        return fail("The Vulkan surface reported a zero-sized extent.");
    }
    report.width = extent.width;
    report.height = extent.height;

    VkCompositeAlphaFlagBitsKHR composite_alpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    const VkCompositeAlphaFlagBitsKHR alpha_options[] = {
        VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
        VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR,
        VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR
    };
    bool alpha_found = false;
    for (const auto alpha : alpha_options) {
        if ((capabilities.supportedCompositeAlpha & alpha) != 0) {
            composite_alpha = alpha;
            alpha_found = true;
            break;
        }
    }
    if (!alpha_found) return fail("No supported composite-alpha mode was reported.");

    std::uint32_t image_count = capabilities.minImageCount + 1;
    if (capabilities.maxImageCount > 0 && image_count > capabilities.maxImageCount) {
        image_count = capabilities.maxImageCount;
    }

    const float queue_priority = 1.0F;
    std::vector<VkDeviceQueueCreateInfo> queue_infos;
    VkDeviceQueueCreateInfo graphics_info{};
    graphics_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    graphics_info.queueFamilyIndex = graphics_family;
    graphics_info.queueCount = 1;
    graphics_info.pQueuePriorities = &queue_priority;
    queue_infos.push_back(graphics_info);
    if (present_family != graphics_family) {
        VkDeviceQueueCreateInfo present_info{};
        present_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        present_info.queueFamilyIndex = present_family;
        present_info.queueCount = 1;
        present_info.pQueuePriorities = &queue_priority;
        queue_infos.push_back(present_info);
    }

    const char* device_extensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    VkDeviceCreateInfo device_info{};
    device_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    device_info.queueCreateInfoCount = static_cast<std::uint32_t>(queue_infos.size());
    device_info.pQueueCreateInfos = queue_infos.data();
    device_info.enabledExtensionCount = 1;
    device_info.ppEnabledExtensionNames = device_extensions;
    result = vkCreateDevice(selected, &device_info, nullptr, &cleanup.device);
    if (result != VK_SUCCESS) return fail("vkCreateDevice with VK_KHR_swapchain failed.", result);

    VkQueue graphics_queue = VK_NULL_HANDLE;
    VkQueue present_queue = VK_NULL_HANDLE;
    vkGetDeviceQueue(cleanup.device, graphics_family, 0, &graphics_queue);
    vkGetDeviceQueue(cleanup.device, present_family, 0, &present_queue);
    if (graphics_queue == VK_NULL_HANDLE || present_queue == VK_NULL_HANDLE) {
        return fail("A requested graphics or presentation queue handle is null.");
    }

    const std::uint32_t queue_families[] = {graphics_family, present_family};
    VkSwapchainCreateInfoKHR swapchain_info{};
    swapchain_info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    swapchain_info.surface = cleanup.surface;
    swapchain_info.minImageCount = image_count;
    swapchain_info.imageFormat = chosen_format.format;
    swapchain_info.imageColorSpace = chosen_format.colorSpace;
    swapchain_info.imageExtent = extent;
    swapchain_info.imageArrayLayers = 1;
    swapchain_info.imageUsage = swapchain_usage;
    if (graphics_family != present_family) {
        swapchain_info.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        swapchain_info.queueFamilyIndexCount = 2;
        swapchain_info.pQueueFamilyIndices = queue_families;
    } else {
        swapchain_info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }
    swapchain_info.preTransform = capabilities.currentTransform;
    swapchain_info.compositeAlpha = composite_alpha;
    swapchain_info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    swapchain_info.clipped = VK_TRUE;
    result = vkCreateSwapchainKHR(cleanup.device, &swapchain_info,
                                  nullptr, &cleanup.swapchain);
    if (result != VK_SUCCESS) return fail("vkCreateSwapchainKHR failed.", result);
    report.swapchain_created = true;

    std::uint32_t image_total = 0;
    result = vkGetSwapchainImagesKHR(
        cleanup.device, cleanup.swapchain, &image_total, nullptr);
    if (result != VK_SUCCESS || image_total == 0) {
        return fail("The swapchain returned no images.", result);
    }
    std::vector<VkImage> images(image_total);
    result = vkGetSwapchainImagesKHR(
        cleanup.device, cleanup.swapchain, &image_total, images.data());
    if (result != VK_SUCCESS) return fail("Swapchain-image retrieval failed.", result);
    images.resize(image_total);
    report.swapchain_image_count = image_total;

    VkCommandPoolCreateInfo pool_info{};
    pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pool_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pool_info.queueFamilyIndex = graphics_family;
    result = vkCreateCommandPool(cleanup.device, &pool_info, nullptr,
                                 &cleanup.command_pool);
    if (result != VK_SUCCESS) return fail("vkCreateCommandPool failed.", result);

    VkCommandBufferAllocateInfo command_info{};
    command_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    command_info.commandPool = cleanup.command_pool;
    command_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    command_info.commandBufferCount = 1;
    VkCommandBuffer command_buffer = VK_NULL_HANDLE;
    result = vkAllocateCommandBuffers(cleanup.device, &command_info, &command_buffer);
    if (result != VK_SUCCESS) return fail("vkAllocateCommandBuffers failed.", result);

    VkSemaphoreCreateInfo semaphore_info{};
    semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    result = vkCreateSemaphore(cleanup.device, &semaphore_info, nullptr,
                               &cleanup.acquired);
    if (result != VK_SUCCESS) return fail("Creating the image-acquired semaphore failed.", result);
    result = vkCreateSemaphore(cleanup.device, &semaphore_info, nullptr,
                               &cleanup.rendered);
    if (result != VK_SUCCESS) return fail("Creating the render-finished semaphore failed.", result);
    VkFenceCreateInfo fence_info{};
    fence_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    result = vkCreateFence(cleanup.device, &fence_info, nullptr, &cleanup.submitted);
    if (result != VK_SUCCESS) return fail("Creating the submission fence failed.", result);

    std::uint32_t image_index = 0;
    result = vkAcquireNextImageKHR(cleanup.device, cleanup.swapchain,
        std::numeric_limits<std::uint64_t>::max(), cleanup.acquired,
        VK_NULL_HANDLE, &image_index);
    if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
        return fail("vkAcquireNextImageKHR failed.", result);
    }

    VkCommandBufferBeginInfo begin_info{};
    begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    result = vkBeginCommandBuffer(command_buffer, &begin_info);
    if (result != VK_SUCCESS) return fail("vkBeginCommandBuffer failed.", result);

    const VkClearColorValue clear_color{{0.08F, 0.32F, 0.68F, 1.0F}};
    if (use_transfer_clear) {
        VkImageMemoryBarrier to_transfer{};
        to_transfer.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        to_transfer.srcAccessMask = 0;
        to_transfer.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        to_transfer.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        to_transfer.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        to_transfer.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        to_transfer.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        to_transfer.image = images[image_index];
        to_transfer.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        to_transfer.subresourceRange.baseMipLevel = 0;
        to_transfer.subresourceRange.levelCount = 1;
        to_transfer.subresourceRange.baseArrayLayer = 0;
        to_transfer.subresourceRange.layerCount = 1;
        vkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
            VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr,
            1, &to_transfer);

        VkImageSubresourceRange color_range{};
        color_range.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        color_range.baseMipLevel = 0;
        color_range.levelCount = 1;
        color_range.baseArrayLayer = 0;
        color_range.layerCount = 1;
        vkCmdClearColorImage(command_buffer, images[image_index],
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &clear_color, 1, &color_range);

        VkImageMemoryBarrier to_present{};
        to_present.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        to_present.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        to_present.dstAccessMask = 0;
        to_present.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        to_present.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        to_present.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        to_present.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        to_present.image = images[image_index];
        to_present.subresourceRange = color_range;
        vkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_TRANSFER_BIT,
            VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, nullptr, 0, nullptr,
            1, &to_present);
    } else {
        VkAttachmentDescription color_attachment{};
        color_attachment.format = chosen_format.format;
        color_attachment.samples = VK_SAMPLE_COUNT_1_BIT;
        color_attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        color_attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        color_attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        color_attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        color_attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        color_attachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

        VkAttachmentReference color_reference{};
        color_reference.attachment = 0;
        color_reference.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

        VkSubpassDescription subpass{};
        subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        subpass.colorAttachmentCount = 1;
        subpass.pColorAttachments = &color_reference;

        VkSubpassDependency dependency{};
        dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
        dependency.dstSubpass = 0;
        dependency.srcStageMask = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
        dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        dependency.srcAccessMask = 0;
        dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

        VkRenderPassCreateInfo render_pass_info{};
        render_pass_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
        render_pass_info.attachmentCount = 1;
        render_pass_info.pAttachments = &color_attachment;
        render_pass_info.subpassCount = 1;
        render_pass_info.pSubpasses = &subpass;
        render_pass_info.dependencyCount = 1;
        render_pass_info.pDependencies = &dependency;
        result = vkCreateRenderPass(cleanup.device, &render_pass_info, nullptr,
                                    &cleanup.render_pass);
        if (result != VK_SUCCESS) return fail("vkCreateRenderPass for color-attachment fallback failed.", result);

        VkImageViewCreateInfo view_info{};
        view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        view_info.image = images[image_index];
        view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view_info.format = chosen_format.format;
        view_info.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
        view_info.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
        view_info.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
        view_info.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
        view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        view_info.subresourceRange.baseMipLevel = 0;
        view_info.subresourceRange.levelCount = 1;
        view_info.subresourceRange.baseArrayLayer = 0;
        view_info.subresourceRange.layerCount = 1;
        result = vkCreateImageView(cleanup.device, &view_info, nullptr,
                                   &cleanup.image_view);
        if (result != VK_SUCCESS) return fail("Creating the swapchain image view for color-attachment fallback failed.", result);

        VkFramebufferCreateInfo framebuffer_info{};
        framebuffer_info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebuffer_info.renderPass = cleanup.render_pass;
        framebuffer_info.attachmentCount = 1;
        framebuffer_info.pAttachments = &cleanup.image_view;
        framebuffer_info.width = extent.width;
        framebuffer_info.height = extent.height;
        framebuffer_info.layers = 1;
        result = vkCreateFramebuffer(cleanup.device, &framebuffer_info, nullptr,
                                     &cleanup.framebuffer);
        if (result != VK_SUCCESS) return fail("Creating the fallback framebuffer failed.", result);

        VkClearValue clear_value{};
        clear_value.color = clear_color;
        VkRenderPassBeginInfo render_begin{};
        render_begin.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        render_begin.renderPass = cleanup.render_pass;
        render_begin.framebuffer = cleanup.framebuffer;
        render_begin.renderArea.offset = {0, 0};
        render_begin.renderArea.extent = extent;
        render_begin.clearValueCount = 1;
        render_begin.pClearValues = &clear_value;
        vkCmdBeginRenderPass(command_buffer, &render_begin, VK_SUBPASS_CONTENTS_INLINE);
        vkCmdEndRenderPass(command_buffer);
    }
    result = vkEndCommandBuffer(command_buffer);
    if (result != VK_SUCCESS) return fail("vkEndCommandBuffer failed.", result);

    const VkPipelineStageFlags wait_stage = use_transfer_clear
        ? VK_PIPELINE_STAGE_TRANSFER_BIT
        : VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo submit_info{};
    submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit_info.waitSemaphoreCount = 1;
    submit_info.pWaitSemaphores = &cleanup.acquired;
    submit_info.pWaitDstStageMask = &wait_stage;
    submit_info.commandBufferCount = 1;
    submit_info.pCommandBuffers = &command_buffer;
    submit_info.signalSemaphoreCount = 1;
    submit_info.pSignalSemaphores = &cleanup.rendered;
    result = vkQueueSubmit(graphics_queue, 1, &submit_info, cleanup.submitted);
    if (result != VK_SUCCESS) return fail("vkQueueSubmit for the clear frame failed.", result);
    report.frame_submitted = true;

    VkPresentInfoKHR present_info{};
    present_info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    present_info.waitSemaphoreCount = 1;
    present_info.pWaitSemaphores = &cleanup.rendered;
    present_info.swapchainCount = 1;
    present_info.pSwapchains = &cleanup.swapchain;
    present_info.pImageIndices = &image_index;
    result = vkQueuePresentKHR(present_queue, &present_info);
    if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
        return fail("vkQueuePresentKHR failed.", result);
    }
    report.frame_presented = true;

    result = vkWaitForFences(cleanup.device, 1, &cleanup.submitted,
        VK_TRUE, 10'000'000'000ULL);
    if (result != VK_SUCCESS) return fail("Waiting for the frame submission failed.", result);
    result = vkQueueWaitIdle(present_queue);
    if (result != VK_SUCCESS) return fail("Waiting for the presentation queue failed.", result);

    const ULONGLONG display_until = GetTickCount64() + kWindowDisplayMs;
    MSG message{};
    while (GetTickCount64() < display_until) {
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        Sleep(10);
    }

    report.success = true;
    report.vk_result = VK_SUCCESS;
    return report;
}

void print_usage() {
    std::cout << "FF-GPU Vulkan Win32 presentation probe\n\n"
              << "Usage: ff-gpu-vulkan-present-probe --luid HIGH:LOW [--json] [--help]\n\n"
              << "  --luid HIGH:LOW  Select the Vulkan physical device by its Windows LUID.\n"
              << "  --json           Emit a machine-readable result.\n"
              << "  --help           Show help without loading Vulkan.\n"
              << "  Clear path: transfer clear when supported; otherwise color-attachment render pass.\n";
}

void print_report(const PresentResult& report, bool json) {
    if (json) {
        std::cout << "{\n"
                  << "  \"schema_version\": 1,\n"
                  << "  \"success\": " << (report.success ? "true" : "false") << ",\n"
                  << "  \"requested_luid\": \"" << json_escape(report.requested_luid) << "\",\n"
                  << "  \"device_name\": \"" << json_escape(report.device_name) << "\",\n"
                  << "  \"vendor\": \"" << report.vendor << "\",\n"
                  << "  \"vendor_id\": \"0x" << std::hex << std::uppercase << report.vendor_id << "\",\n"
                  << "  \"device_id\": \"0x" << report.device_id << std::dec << "\",\n"
                  << "  \"graphics_queue_family\": ";
        if (report.graphics_queue_family == UINT32_MAX) std::cout << "null,\n";
        else std::cout << report.graphics_queue_family << ",\n";
        std::cout << "  \"present_queue_family\": ";
        if (report.present_queue_family == UINT32_MAX) std::cout << "null,\n";
        else std::cout << report.present_queue_family << ",\n";
        std::cout << "  \"surface_created\": " << (report.surface_created ? "true" : "false") << ",\n"
                  << "  \"swapchain_created\": " << (report.swapchain_created ? "true" : "false") << ",\n"
                  << "  \"frame_submitted\": " << (report.frame_submitted ? "true" : "false") << ",\n"
                  << "  \"frame_presented\": " << (report.frame_presented ? "true" : "false") << ",\n"
                  << "  \"swapchain_image_count\": " << report.swapchain_image_count << ",\n"
                  << "  \"extent\": {\"width\": " << report.width << ", \"height\": " << report.height << "},\n"
                  << "  \"image_format\": " << report.image_format << ",\n"
                  << "  \"clear_method\": \"" << json_escape(report.clear_method) << "\",\n"
                  << "  \"vk_result\": " << report.vk_result << ",\n"
                  << "  \"error\": \"" << json_escape(report.error) << "\"\n"
                  << "}\n";
    } else {
        std::cout << "FF-GPU Vulkan Win32 presentation probe\n"
                  << "Requested LUID: " << report.requested_luid << "\n"
                  << "Selected device: " << (report.device_name.empty() ? "(not selected)" : report.device_name)
                  << " [" << report.vendor << "]\n"
                  << "Graphics queue family: ";
        if (report.graphics_queue_family == UINT32_MAX) std::cout << "unavailable\n";
        else std::cout << report.graphics_queue_family << "\n";
        std::cout << "Present queue family: ";
        if (report.present_queue_family == UINT32_MAX) std::cout << "unavailable\n";
        else std::cout << report.present_queue_family << "\n";
        std::cout << "Surface: " << (report.surface_created ? "created" : "not created") << "\n"
                  << "Swapchain: " << (report.swapchain_created ? "created" : "not created") << "\n"
                  << "Frame submitted: " << (report.frame_submitted ? "yes" : "no") << "\n"
                  << "Frame presented: " << (report.frame_presented ? "yes" : "no") << "\n"
                  << "Clear method: " << (report.clear_method.empty() ? "not selected" : report.clear_method) << "\n";
        if (report.success) {
            std::cout << "Diagnostic clear frame was presented successfully.\n"
                      << "Extent: " << report.width << "x" << report.height << "\n"
                      << "Swapchain images: " << report.swapchain_image_count << "\n";
        } else {
            std::cout << "Presentation test FAILED: " << report.error
                      << " (VkResult " << report.vk_result << ")\n";
        }
    }
}

} // namespace

int main(int argc, char* argv[]) {
    bool json = false;
    std::string luid;
    bool has_luid = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        if (arg == "--json") {
            json = true;
        } else if (arg == "--luid") {
            if (has_luid || i + 1 >= argc) {
                std::cerr << "--luid requires exactly one HIGH:LOW value.\n";
                return 2;
            }
            if (!normalize_luid(argv[++i], luid)) {
                std::cerr << "Invalid LUID. Expected HIGH:LOW with up to eight hexadecimal digits per half.\n";
                return 2;
            }
            has_luid = true;
        } else if (arg == "--help" || arg == "-h") {
            print_usage();
            return 0;
        } else {
            std::cerr << "Unknown argument: " << arg << "\n";
            print_usage();
            return 2;
        }
    }
    if (!has_luid) {
        std::cerr << "--luid is required.\n";
        print_usage();
        return 2;
    }

    const PresentResult report = present_on_luid(luid);
    print_report(report, json);
    return report.success ? 0 : 1;
}
