#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <vulkan/vulkan.h>

#include <cstdint>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <sstream>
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
    std::string device_uuid;
    std::string driver_uuid;
    bool device_luid_valid = false;
    std::string device_luid;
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
    for (const auto& queue : queues) {
        if (queue.queueCount == 0) continue;
        info.has_graphics_queue |=
            (queue.queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0;
        info.has_compute_queue |=
            (queue.queueFlags & VK_QUEUE_COMPUTE_BIT) != 0;
        info.has_transfer_queue |=
            (queue.queueFlags & VK_QUEUE_TRANSFER_BIT) != 0;
    }
}

void print_json(const std::vector<DeviceInfo>& devices,
                std::uint32_t instance_api_version) {
    std::cout << "{\n  \"schema_version\": 1,\n"
              << "  \"vulkan_available\": true,\n"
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
                  << "      \"has_graphics_queue\": "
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
    std::cout << "]\n}\n";
}

void print_human(const std::vector<DeviceInfo>& devices,
                 std::uint32_t instance_api_version) {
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
    std::cout << "Note: this tool enumerates Vulkan physical devices. It does "
                 "not create a logical device or select the emulator renderer.\n";
}

void print_usage() {
    std::cout << "FF-GPU Runtime Vulkan physical-device probe\n\n"
              << "Usage: ff-gpu-vulkan-probe [--json] [--help]\n\n"
              << "  --json   Emit schema-versioned JSON.\n"
              << "  --help   Show help without loading the Vulkan runtime.\n";
}

} // namespace

int main(int argc, char* argv[]) {
    bool json_output = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        if (arg == "--json") {
            json_output = true;
        } else if (arg == "--help" || arg == "-h") {
            print_usage();
            return 0;
        } else {
            std::cerr << "Unknown argument: " << arg << "\n";
            print_usage();
            return 2;
        }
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
            std::cout << "{\n  \"schema_version\": 1,\n"
                      << "  \"vulkan_available\": false,\n"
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

    vkDestroyInstance(instance, nullptr);
    if (json_output) {
        print_json(devices, requested_api_version);
    } else {
        print_human(devices, requested_api_version);
    }
    return 0;
}
