#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <vulkan/vulkan.h>
#include "../common/capture_metadata.h"

#include <charconv>
#include <cstdint>
#include <cstring>
#include <limits>
#include <optional>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

struct DeviceInfo {
    std::uint32_t index = 0;
    std::string name;
    std::uint32_t vendor_id = 0;
    std::uint32_t device_id = 0;
    VkPhysicalDeviceType device_type = VK_PHYSICAL_DEVICE_TYPE_OTHER;
    std::uint32_t api_version = 0;
    std::uint32_t driver_version = 0;
    std::uint64_t device_local_heap_bytes = 0;
    std::uint64_t total_heap_bytes = 0;
    std::uint32_t queue_family_count = 0;
    bool has_graphics_queue = false;
    bool has_compute_queue = false;
    bool has_transfer_queue = false;
    std::uint32_t graphics_queue_family_index =
        std::numeric_limits<std::uint32_t>::max();
    std::string device_uuid;
    std::string driver_uuid;
    bool device_luid_valid = false;
    std::string device_luid;
};

struct SelectionResult {
    bool success = false;
    std::string requested_luid;
    std::uint32_t device_index = std::numeric_limits<std::uint32_t>::max();
    std::string device_name;
    std::uint32_t graphics_queue_family_index =
        std::numeric_limits<std::uint32_t>::max();
    std::int32_t vk_result = VK_SUCCESS;
    std::string error;
};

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

std::string device_type_name(VkPhysicalDeviceType type) {
    switch (type) {
    case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU: return "integrated";
    case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU: return "discrete";
    case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU: return "virtual";
    case VK_PHYSICAL_DEVICE_TYPE_CPU: return "cpu";
    default: return "other";
    }
}

std::string version_string(std::uint32_t version) {
    std::ostringstream stream;
    stream << VK_VERSION_MAJOR(version) << "."
           << VK_VERSION_MINOR(version) << "."
           << VK_VERSION_PATCH(version);
    return stream.str();
}

std::string hex_bytes(const std::uint8_t* bytes, std::size_t count) {
    std::ostringstream stream;
    stream << std::hex << std::uppercase << std::setfill('0');
    for (std::size_t index = 0; index < count; ++index) {
        if (index != 0) stream << ":";
        stream << std::setw(2) << static_cast<unsigned int>(bytes[index]);
    }
    return stream.str();
}

std::string luid_string(const std::uint8_t* bytes) {
    LUID luid{};
    static_assert(sizeof(luid) == VK_LUID_SIZE,
                  "Windows LUID must match Vulkan's 8-byte LUID");
    std::memcpy(&luid, bytes, VK_LUID_SIZE);
    std::ostringstream stream;
    stream << "0x" << std::uppercase << std::hex << std::setfill('0')
           << std::setw(8) << static_cast<std::uint32_t>(luid.HighPart)
           << ":0x" << std::setw(8) << luid.LowPart;
    return stream.str();
}

bool parse_hex_u32(std::string_view value, std::uint32_t& parsed) {
    if (value.size() >= 2 && value[0] == '0' &&
        (value[1] == 'x' || value[1] == 'X')) value.remove_prefix(2);
    if (value.empty() || value.size() > 8) return false;
    std::uint32_t result = 0;
    const auto conversion =
        std::from_chars(value.data(), value.data() + value.size(), result, 16);
    if (conversion.ec != std::errc{} ||
        conversion.ptr != value.data() + value.size()) return false;
    parsed = result;
    return true;
}

bool normalize_luid(std::string_view input, std::string& normalized) {
    const auto separator = input.find(':');
    if (separator == std::string_view::npos ||
        input.find(':', separator + 1) != std::string_view::npos) return false;
    std::uint32_t high = 0, low = 0;
    if (!parse_hex_u32(input.substr(0, separator), high) ||
        !parse_hex_u32(input.substr(separator + 1), low)) return false;
    std::ostringstream output;
    output << "0x" << std::uppercase << std::hex << std::setfill('0')
           << std::setw(8) << high << ":0x" << std::setw(8) << low;
    normalized = output.str();
    return true;
}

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

void collect_device(VkPhysicalDevice physical_device,
                    std::uint32_t index,
                    std::uint32_t instance_api_version,
                    PFN_vkGetPhysicalDeviceProperties2 get_properties2,
                    DeviceInfo& info) {
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(physical_device, &properties);

    info.index = index;
    info.name = properties.deviceName;
    info.vendor_id = properties.vendorID;
    info.device_id = properties.deviceID;
    info.device_type = properties.deviceType;
    info.api_version = properties.apiVersion;
    info.driver_version = properties.driverVersion;

    if (get_properties2 != nullptr &&
        instance_api_version >= VK_API_VERSION_1_1 &&
        properties.apiVersion >= VK_API_VERSION_1_1) {
        VkPhysicalDeviceIDProperties id_properties{};
        id_properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES;
        VkPhysicalDeviceProperties2 properties2{};
        properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
        properties2.pNext = &id_properties;
        get_properties2(physical_device, &properties2);

        info.device_uuid = hex_bytes(id_properties.deviceUUID, VK_UUID_SIZE);
        info.driver_uuid = hex_bytes(id_properties.driverUUID, VK_UUID_SIZE);
        info.device_luid_valid = id_properties.deviceLUIDValid == VK_TRUE;
        if (info.device_luid_valid) {
            info.device_luid = luid_string(id_properties.deviceLUID);
        }
    }

    VkPhysicalDeviceMemoryProperties memory{};
    vkGetPhysicalDeviceMemoryProperties(physical_device, &memory);
    for (std::uint32_t heap_index = 0;
         heap_index < memory.memoryHeapCount; ++heap_index) {
        const auto& heap = memory.memoryHeaps[heap_index];
        info.total_heap_bytes += heap.size;
        if ((heap.flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) != 0) {
            info.device_local_heap_bytes += heap.size;
        }
    }

    vkGetPhysicalDeviceQueueFamilyProperties(
        physical_device, &info.queue_family_count, nullptr);
    std::vector<VkQueueFamilyProperties> queues(info.queue_family_count);
    if (!queues.empty()) {
        vkGetPhysicalDeviceQueueFamilyProperties(
            physical_device, &info.queue_family_count, queues.data());
    }
    for (std::uint32_t queue_index = 0;
         queue_index < queues.size(); ++queue_index) {
        const auto& queue = queues[queue_index];
        if (queue.queueCount == 0) continue;
        const bool graphics =
            (queue.queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0;
        info.has_graphics_queue |= graphics;
        info.has_compute_queue |=
            (queue.queueFlags & VK_QUEUE_COMPUTE_BIT) != 0;
        info.has_transfer_queue |=
            (queue.queueFlags & VK_QUEUE_TRANSFER_BIT) != 0;
        if (graphics &&
            info.graphics_queue_family_index ==
                std::numeric_limits<std::uint32_t>::max()) {
            info.graphics_queue_family_index = queue_index;
        }
    }
}

SelectionResult create_selected_device(
    const std::vector<VkPhysicalDevice>& physical_devices,
    const std::vector<DeviceInfo>& devices,
    std::uint32_t instance_api_version,
    PFN_vkGetPhysicalDeviceProperties2 get_properties2,
    const std::string& requested_luid) {
    SelectionResult selection;
    selection.requested_luid = requested_luid;
    if (instance_api_version < VK_API_VERSION_1_1 ||
        get_properties2 == nullptr) {
        selection.error =
            "Vulkan 1.1 device identity properties are unavailable; "
            "cannot safely select by Windows adapter LUID.";
        return selection;
    }

    std::uint32_t matched_index =
        std::numeric_limits<std::uint32_t>::max();
    for (std::uint32_t index = 0; index < devices.size(); ++index) {
        const auto& device = devices[index];
        if (!device.device_luid_valid) continue;
        std::string normalized;
        if (!normalize_luid(device.device_luid, normalized) ||
            normalized != requested_luid) continue;
        if (matched_index != std::numeric_limits<std::uint32_t>::max()) {
            selection.error =
                "The requested LUID identifies multiple Vulkan physical "
                "device records; refusing ambiguous selection.";
            return selection;
        }
        matched_index = index;
    }
    if (matched_index == std::numeric_limits<std::uint32_t>::max()) {
        selection.error =
            "No Vulkan physical device exposed the requested valid Windows "
            "LUID. No name/index fallback was attempted.";
        return selection;
    }

    const auto& info = devices[matched_index];
    selection.device_index = info.index;
    selection.device_name = info.name;
    selection.graphics_queue_family_index =
        info.graphics_queue_family_index;
    if (!info.has_graphics_queue ||
        selection.graphics_queue_family_index ==
            std::numeric_limits<std::uint32_t>::max()) {
        selection.error =
            "The matched Vulkan device has no usable graphics queue family.";
        return selection;
    }

    const float queue_priority = 1.0F;
    VkDeviceQueueCreateInfo queue_info{};
    queue_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queue_info.queueFamilyIndex = selection.graphics_queue_family_index;
    queue_info.queueCount = 1;
    queue_info.pQueuePriorities = &queue_priority;
    VkDeviceCreateInfo device_info{};
    device_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    device_info.queueCreateInfoCount = 1;
    device_info.pQueueCreateInfos = &queue_info;

    VkDevice logical_device = VK_NULL_HANDLE;
    const VkResult create_result = vkCreateDevice(
        physical_devices[matched_index], &device_info, nullptr,
        &logical_device);
    selection.vk_result = static_cast<std::int32_t>(create_result);
    if (create_result != VK_SUCCESS) {
        selection.error =
            "vkCreateDevice failed for the LUID-matched physical device.";
        return selection;
    }

    VkQueue graphics_queue = VK_NULL_HANDLE;
    vkGetDeviceQueue(logical_device,
                     selection.graphics_queue_family_index, 0,
                     &graphics_queue);
    if (graphics_queue == VK_NULL_HANDLE) {
        selection.error = "vkGetDeviceQueue returned a null graphics queue.";
        vkDestroyDevice(logical_device, nullptr);
        return selection;
    }
    // This probe validates device/queue creation only: no surface, swapchain
    // or emulator renderer is created here.
    vkDestroyDevice(logical_device, nullptr);
    selection.success = true;
    return selection;
}

void print_json(const std::vector<DeviceInfo>& devices,
                std::uint32_t instance_api_version,
                const SelectionResult* selection,
                const ff_gpu::CaptureMetadata& capture_metadata) {
    std::cout << "{\n  \"schema_version\": 1,\n";
    if (!ff_gpu::write_capture_metadata_json(std::cout, capture_metadata)) {
        throw std::runtime_error("could not serialize capture metadata");
    }
    std::cout << "  \"vulkan_available\": true,\n"
              << "  \"instance_api_version\": \""
              << version_string(instance_api_version) << "\",\n"
              << "  \"devices\": [";
    for (std::size_t i = 0; i < devices.size(); ++i) {
        const auto& d = devices[i];
        if (i != 0) std::cout << ",";
        std::cout << "\n    {\n"
                  << "      \"index\": " << d.index << ",\n"
                  << "      \"name\": \"" << json_escape(d.name) << "\",\n"
                  << "      \"vendor\": \"" << vendor_name(d.vendor_id) << "\",\n"
                  << "      \"vendor_id\": \"0x" << std::hex << std::uppercase
                  << d.vendor_id << "\",\n"
                  << "      \"device_id\": \"0x" << d.device_id << std::dec
                  << "\",\n"
                  << "      \"device_type\": \"" << device_type_name(d.device_type)
                  << "\",\n"
                  << "      \"api_version\": \"" << version_string(d.api_version)
                  << "\",\n"
                  << "      \"driver_version_raw\": \"0x" << std::hex
                  << std::uppercase << d.driver_version << std::dec << "\",\n"
                  << "      \"device_local_heap_bytes\": "
                  << d.device_local_heap_bytes << ",\n"
                  << "      \"total_heap_bytes\": " << d.total_heap_bytes << ",\n"
                  << "      \"queue_family_count\": " << d.queue_family_count << ",\n"
                  << "      \"graphics_queue_family_index\": ";
        if (d.graphics_queue_family_index ==
            std::numeric_limits<std::uint32_t>::max()) std::cout << "null,\n";
        else std::cout << d.graphics_queue_family_index << ",\n";
        std::cout << "      \"has_graphics_queue\": "
                  << (d.has_graphics_queue ? "true" : "false") << ",\n"
                  << "      \"has_compute_queue\": "
                  << (d.has_compute_queue ? "true" : "false") << ",\n"
                  << "      \"has_transfer_queue\": "
                  << (d.has_transfer_queue ? "true" : "false") << ",\n"
                  << "      \"device_uuid\": \"" << d.device_uuid << "\",\n"
                  << "      \"driver_uuid\": \"" << d.driver_uuid << "\",\n"
                  << "      \"device_luid_valid\": "
                  << (d.device_luid_valid ? "true" : "false") << ",\n"
                  << "      \"device_luid\": \"" << d.device_luid << "\"\n"
                  << "    }";
    }
    if (!devices.empty()) std::cout << "\n  ";
    std::cout << "],\n  \"selection\": ";
    if (selection == nullptr) {
        std::cout << "null";
    } else {
        std::cout << "{\n"
                  << "    \"success\": "
                  << (selection->success ? "true" : "false") << ",\n"
                  << "    \"requested_luid\": \"" 
                  << json_escape(selection->requested_luid) << "\",\n"
                  << "    \"device_index\": ";
        if (selection->device_index ==
            std::numeric_limits<std::uint32_t>::max()) std::cout << "null,\n";
        else std::cout << selection->device_index << ",\n";
        std::cout << "    \"device_name\": \""
                  << json_escape(selection->device_name) << "\",\n"
                  << "    \"graphics_queue_family_index\": ";
        if (selection->graphics_queue_family_index ==
            std::numeric_limits<std::uint32_t>::max()) std::cout << "null,\n";
        else std::cout << selection->graphics_queue_family_index << ",\n";
        std::cout << "    \"logical_device_created\": "
                  << (selection->success ? "true" : "false") << ",\n"
                  << "    \"vk_result\": " << selection->vk_result << ",\n"
                  << "    \"error\": \"" << json_escape(selection->error)
                  << "\"\n  }";
    }
    std::cout << "\n}\n";
}

void print_human(const std::vector<DeviceInfo>& devices,
                 std::uint32_t instance_api_version,
                 const SelectionResult* selection) {
    std::cout << "FF-GPU Runtime - Vulkan physical-device inventory\n"
              << "Vulkan instance API: " << version_string(instance_api_version)
              << "\nPhysical devices found: " << devices.size() << "\n\n";
    for (const auto& d : devices) {
        std::cout << "[" << d.index << "] " << d.name << "\n"
                  << "    Vendor: " << vendor_name(d.vendor_id)
                  << " (0x" << std::hex << std::uppercase << d.vendor_id
                  << "), device: 0x" << d.device_id << std::dec << "\n"
                  << "    Type: " << device_type_name(d.device_type) << "\n"
                  << "    Vulkan API: " << version_string(d.api_version) << "\n"
                  << "    Driver version (raw): 0x" << std::hex
                  << std::uppercase << d.driver_version << std::dec << "\n"
                  << "    Device-local heaps: " << std::fixed
                  << std::setprecision(2)
                  << (static_cast<double>(d.device_local_heap_bytes) /
                      (1024.0 * 1024.0 * 1024.0)) << " GiB\n"
                  << "    Total heaps: "
                  << (static_cast<double>(d.total_heap_bytes) /
                      (1024.0 * 1024.0 * 1024.0)) << " GiB\n"
                  << "    Queue families: " << d.queue_family_count
                  << " (graphics=" << (d.has_graphics_queue ? "yes" : "no")
                  << ", compute=" << (d.has_compute_queue ? "yes" : "no")
                  << ", transfer=" << (d.has_transfer_queue ? "yes" : "no")
                  << ")\n";
        if (d.has_graphics_queue) {
            std::cout << "    Graphics queue family index: "
                      << d.graphics_queue_family_index << "\n";
        }
        if (!d.device_uuid.empty()) {
            std::cout << "    Device UUID: " << d.device_uuid << "\n"
                      << "    Driver UUID: " << d.driver_uuid << "\n";
        } else {
            std::cout << "    Device UUID/LUID: unavailable (Vulkan 1.1 "
                         "properties not exposed)\n";
        }
        std::cout << "    DXGI-correlatable LUID: "
                  << (d.device_luid_valid ? d.device_luid : "unavailable")
                  << "\n\n";
    }
    if (selection == nullptr) {
        std::cout << "Note: inventory only; no logical device was created.\n";
    } else if (selection->success) {
        std::cout << "Logical-device selection: SUCCESS\n"
                  << "    Requested LUID: " << selection->requested_luid << "\n"
                  << "    Selected device: " << selection->device_name
                  << " (Vulkan index " << selection->device_index << ")\n"
                  << "    Graphics queue family: "
                  << selection->graphics_queue_family_index << "\n"
                  << "Note: device and queue were created and verified, then "
                     "destroyed. No surface, swapchain or rendering was done.\n";
    } else {
        std::cout << "Logical-device selection: FAILED\n"
                  << "    Requested LUID: " << selection->requested_luid << "\n"
                  << "    Reason: " << selection->error << "\n";
    }
}

void print_usage() {
    std::cout << "FF-GPU Runtime Vulkan device-selection probe\n\n"
              << "Usage: ff-gpu-vulkan-probe [--json] "
                 "[--select-luid HIGH:LOW] [--help]\n\n"
              << "  --json                 Emit schema-versioned JSON.\n"
              << "  --select-luid HIGH:LOW Create a logical device on the unique "
                 "Vulkan GPU\n"
                 "                         with this Windows LUID "
                 "(example 0x12345678:0x9ABCDEF0).\n"
              << "  --capture-session-id ID Tag this report with a shared capture session ID.\n"
              << "  --help                 Show help without loading Vulkan.\n";
}

} // namespace

int main(int argc, char* argv[]) {
    bool json_output = false;
    std::optional<std::string> select_luid;
    std::optional<std::string> capture_session_id;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        if (arg == "--json") {
            json_output = true;
        } else if (arg == "--select-luid") {
            if (select_luid.has_value() || i + 1 >= argc) {
                std::cerr << "--select-luid requires exactly one LUID value.\n";
                print_usage();
                return 2;
            }
            std::string normalized;
            if (!normalize_luid(argv[++i], normalized)) {
                std::cerr << "Invalid LUID. Expected HIGH:LOW with up to "
                             "eight hexadecimal digits per half.\n";
                return 2;
            }
            select_luid = std::move(normalized);
        } else if (arg == "--capture-session-id") {
            if (capture_session_id.has_value() || i + 1 >= argc) {
                std::cerr << "--capture-session-id requires one unique identifier.\n";
                print_usage();
                return 2;
            }
            std::string candidate(argv[++i]);
            if (!ff_gpu::valid_capture_session_id(candidate)) {
                std::cerr << "Invalid capture session ID.\n";
                return 2;
            }
            capture_session_id = std::move(candidate);
        } else if (arg == "--help" || arg == "-h") {
            print_usage();
            return 0;
        } else {
            std::cerr << "Unknown argument: " << arg << "\n";
            print_usage();
            return 2;
        }
    }

    const ff_gpu::CaptureMetadata capture_metadata =
        ff_gpu::make_capture_metadata(capture_session_id);
    if (capture_metadata.captured_at_utc.empty()) {
        std::cerr << "Could not obtain a UTC capture timestamp.\n";
        return 1;
    }

    std::uint32_t loader_api_version = VK_API_VERSION_1_0;
    const auto enumerate_version =
        reinterpret_cast<PFN_vkEnumerateInstanceVersion>(
            vkGetInstanceProcAddr(VK_NULL_HANDLE, "vkEnumerateInstanceVersion"));
    if (enumerate_version != nullptr) {
        const VkResult version_result = enumerate_version(&loader_api_version);
        if (version_result != VK_SUCCESS) {
            std::cerr << "vkEnumerateInstanceVersion failed: "
                      << version_result << "\n";
            return 1;
        }
    }

    const std::uint32_t requested_api_version =
        loader_api_version >= VK_API_VERSION_1_1
            ? VK_API_VERSION_1_1 : VK_API_VERSION_1_0;

    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "FF-GPU Runtime Adapter Probe";
    app.applicationVersion = VK_MAKE_API_VERSION(0, 0, 1, 0);
    app.pEngineName = "FF-GPU Runtime";
    app.engineVersion = VK_MAKE_API_VERSION(0, 0, 1, 0);
    app.apiVersion = requested_api_version;

    VkInstanceCreateInfo create_info{};
    create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    create_info.pApplicationInfo = &app;

    VkInstance instance = VK_NULL_HANDLE;
    const VkResult create_result =
        vkCreateInstance(&create_info, nullptr, &instance);
    if (create_result != VK_SUCCESS) {
        if (json_output) {
            std::cout << "{\n  \"schema_version\": 1,\n";
            if (!ff_gpu::write_capture_metadata_json(std::cout, capture_metadata)) {
                std::cerr << "Could not serialize capture metadata.\n";
                return 1;
            }
            std::cout << "  \"vulkan_available\": false,\n"
                      << "  \"error\": \"vkCreateInstance failed with VkResult "
                      << create_result << "\"\n}\n";
        } else {
            std::cerr << "Vulkan instance creation failed (VkResult "
                      << create_result
                      << "). Check that a Vulkan loader and Vulkan-capable "
                         "GPU driver are installed.\n";
        }
        return 1;
    }

    std::uint32_t count = 0;
    VkResult result = vkEnumeratePhysicalDevices(instance, &count, nullptr);
    if (result != VK_SUCCESS) {
        vkDestroyInstance(instance, nullptr);
        std::cerr << "vkEnumeratePhysicalDevices(count) failed: "
                  << result << "\n";
        return 1;
    }

    std::vector<VkPhysicalDevice> physical_devices(count);
    if (count != 0) {
        result = vkEnumeratePhysicalDevices(instance, &count,
                                             physical_devices.data());
        if (result != VK_SUCCESS) {
            vkDestroyInstance(instance, nullptr);
            std::cerr << "vkEnumeratePhysicalDevices(data) failed: "
                      << result << "\n";
            return 1;
        }
        physical_devices.resize(count);
    }

    PFN_vkGetPhysicalDeviceProperties2 get_properties2 = nullptr;
    if (requested_api_version >= VK_API_VERSION_1_1) {
        get_properties2 =
            reinterpret_cast<PFN_vkGetPhysicalDeviceProperties2>(
                vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceProperties2"));
    }

    std::vector<DeviceInfo> devices;
    devices.reserve(physical_devices.size());
    for (std::uint32_t index = 0; index < physical_devices.size(); ++index) {
        DeviceInfo info;
        collect_device(physical_devices[index], index, requested_api_version,
                       get_properties2, info);
        devices.push_back(std::move(info));
    }

    std::optional<SelectionResult> selection;
    if (select_luid.has_value()) {
        selection = create_selected_device(physical_devices, devices,
            requested_api_version, get_properties2, *select_luid);
    }
    if (json_output) {
        print_json(devices, requested_api_version,
                   selection.has_value() ? &*selection : nullptr,
                   capture_metadata);
    } else {
        print_human(devices, requested_api_version,
                    selection.has_value() ? &*selection : nullptr);
    }
    vkDestroyInstance(instance, nullptr);
    return selection.has_value() && !selection->success ? 1 : 0;
}
