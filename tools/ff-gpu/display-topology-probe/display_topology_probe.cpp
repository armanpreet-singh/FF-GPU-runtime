#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

constexpr UINT32 kQueryFlags = QDC_ONLY_ACTIVE_PATHS;
constexpr int kBufferRetryLimit = 5;

struct DisplayPath {
    DISPLAYCONFIG_PATH_INFO path{};
    std::wstring source_name;
    std::wstring source_adapter_path;
    std::wstring target_friendly_name;
    std::wstring target_device_path;
    std::wstring target_adapter_path;
    LONG source_name_error = ERROR_SUCCESS;
    LONG source_adapter_name_error = ERROR_SUCCESS;
    LONG target_name_error = ERROR_SUCCESS;
    LONG target_adapter_name_error = ERROR_SUCCESS;
};

std::string wide_to_utf8(const std::wstring& value) {
    if (value.empty()) {
        return {};
    }
    const int required = WideCharToMultiByte(
        CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (required <= 0) {
        return {};
    }
    std::string converted(static_cast<std::size_t>(required), '\0');
    const int written = WideCharToMultiByte(
        CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), converted.data(), required,
        nullptr, nullptr);
    if (written != required) {
        return {};
    }
    return converted;
}

std::string json_escape(std::string_view input) {
    std::ostringstream escaped;
    for (const unsigned char ch : input) {
        switch (ch) {
        case '"': escaped << "\\\""; break;
        case '\\': escaped << "\\\\"; break;
        case '\b': escaped << "\\b"; break;
        case '\f': escaped << "\\f"; break;
        case '\n': escaped << "\\n"; break;
        case '\r': escaped << "\\r"; break;
        case '\t': escaped << "\\t"; break;
        default:
            if (ch < 0x20) {
                escaped << "\\u" << std::hex << std::setw(4)
                        << std::setfill('0') << static_cast<unsigned int>(ch)
                        << std::dec;
            } else {
                escaped << static_cast<char>(ch);
            }
        }
    }
    return escaped.str();
}

std::string luid_string(const LUID& luid) {
    std::ostringstream stream;
    stream << "0x" << std::uppercase << std::hex << std::setfill('0')
           << std::setw(8) << static_cast<std::uint32_t>(luid.HighPart)
           << ":0x" << std::setw(8) << luid.LowPart;
    return stream.str();
}

std::string output_technology_name(DISPLAYCONFIG_VIDEO_OUTPUT_TECHNOLOGY value) {
    switch (static_cast<int>(value)) {
    case -1: return "OTHER";
    case 0: return "HD15";
    case 1: return "SVIDEO";
    case 2: return "COMPOSITE_VIDEO";
    case 3: return "COMPONENT_VIDEO";
    case 4: return "DVI";
    case 5: return "HDMI";
    case 6: return "LVDS";
    case 8: return "D_JPN";
    case 9: return "SDI";
    case 10: return "DISPLAYPORT_EXTERNAL";
    case 11: return "DISPLAYPORT_EMBEDDED";
    case 12: return "UDI_EXTERNAL";
    case 13: return "UDI_EMBEDDED";
    case 14: return "SDTVDONGLE";
    case 15: return "MIRACAST";
    case 16: return "INDIRECT_WIRED";
    case 17: return "INDIRECT_VIRTUAL";
    default: return "UNKNOWN";
    }
}

LONG query_source_name(const DISPLAYCONFIG_PATH_SOURCE_INFO& source,
                       std::wstring& name) {
    DISPLAYCONFIG_SOURCE_DEVICE_NAME info{};
    info.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME;
    info.header.size = sizeof(info);
    info.header.adapterId = source.adapterId;
    info.header.id = source.id;
    const LONG result = DisplayConfigGetDeviceInfo(&info.header);
    if (result == ERROR_SUCCESS) {
        name = info.viewGdiDeviceName;
    }
    return result;
}

LONG query_target_name(const DISPLAYCONFIG_PATH_TARGET_INFO& target,
                       std::wstring& friendly_name,
                       std::wstring& device_path) {
    DISPLAYCONFIG_TARGET_DEVICE_NAME info{};
    info.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME;
    info.header.size = sizeof(info);
    info.header.adapterId = target.adapterId;
    info.header.id = target.id;
    const LONG result = DisplayConfigGetDeviceInfo(&info.header);
    if (result == ERROR_SUCCESS) {
        friendly_name = info.monitorFriendlyDeviceName;
        device_path = info.monitorDevicePath;
    }
    return result;
}

LONG query_adapter_name(const LUID& adapter_id, std::wstring& device_path) {
    DISPLAYCONFIG_ADAPTER_NAME info{};
    info.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_ADAPTER_NAME;
    info.header.size = sizeof(info);
    info.header.adapterId = adapter_id;
    info.header.id = 0;
    const LONG result = DisplayConfigGetDeviceInfo(&info.header);
    if (result == ERROR_SUCCESS) {
        device_path = info.adapterDevicePath;
    }
    return result;
}

LONG capture_paths(std::vector<DISPLAYCONFIG_PATH_INFO>& paths) {
    for (int attempt = 0; attempt < kBufferRetryLimit; ++attempt) {
        UINT32 path_count = 0;
        UINT32 mode_count = 0;
        LONG result = GetDisplayConfigBufferSizes(
            kQueryFlags, &path_count, &mode_count);
        if (result != ERROR_SUCCESS) {
            return result;
        }

        // Keep non-null backing storage even for a desktop with zero active paths.
        std::vector<DISPLAYCONFIG_PATH_INFO> path_buffer(
            std::max<std::size_t>(1, path_count));
        std::vector<DISPLAYCONFIG_MODE_INFO> mode_buffer(
            std::max<std::size_t>(1, mode_count));

        UINT32 path_capacity = path_count;
        UINT32 mode_capacity = mode_count;
        result = QueryDisplayConfig(
            kQueryFlags,
            &path_capacity,
            path_buffer.data(),
            &mode_capacity,
            mode_buffer.data(),
            nullptr);
        if (result == ERROR_INSUFFICIENT_BUFFER) {
            continue;
        }
        if (result != ERROR_SUCCESS) {
            return result;
        }

        path_buffer.resize(path_capacity);
        paths = std::move(path_buffer);
        return ERROR_SUCCESS;
    }
    return ERROR_INSUFFICIENT_BUFFER;
}

std::vector<DisplayPath> enrich_paths(
    const std::vector<DISPLAYCONFIG_PATH_INFO>& paths) {
    std::vector<DisplayPath> enriched;
    enriched.reserve(paths.size());
    for (const auto& path : paths) {
        DisplayPath record;
        record.path = path;
        record.source_name_error = query_source_name(
            path.sourceInfo, record.source_name);
        record.source_adapter_name_error = query_adapter_name(
            path.sourceInfo.adapterId, record.source_adapter_path);
        record.target_name_error = query_target_name(
            path.targetInfo, record.target_friendly_name,
            record.target_device_path);
        record.target_adapter_name_error = query_adapter_name(
            path.targetInfo.adapterId, record.target_adapter_path);
        enriched.push_back(std::move(record));
    }
    return enriched;
}

void print_json(const std::vector<DisplayPath>& paths) {
    std::cout << "{\n"
              << "  \"schema_version\": 1,\n"
              << "  \"report_kind\": \"ff-gpu-display-topology\",\n"
              << "  \"capture_source\": \"QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS)\",\n"
              << "  \"active_path_count\": " << paths.size() << ",\n"
              << "  \"paths\": [";
    for (std::size_t i = 0; i < paths.size(); ++i) {
        const auto& item = paths[i];
        const auto& source = item.path.sourceInfo;
        const auto& target = item.path.targetInfo;
        if (i != 0) {
            std::cout << ",";
        }
        std::cout << "\n    {\n"
                  << "      \"path_index\": " << i << ",\n"
                  << "      \"active\": "
                  << ((item.path.flags & DISPLAYCONFIG_PATH_ACTIVE) != 0 ? "true" : "false") << ",\n"
                  << "      \"path_flags\": " << item.path.flags << ",\n"
                  << "      \"source\": {\n"
                  << "        \"adapter_luid\": \"" << luid_string(source.adapterId) << "\",\n"
                  << "        \"source_id\": " << source.id << ",\n"
                  << "        \"gdi_device_name\": \"" << json_escape(wide_to_utf8(item.source_name)) << "\",\n"
                  << "        \"adapter_device_path\": \"" << json_escape(wide_to_utf8(item.source_adapter_path)) << "\",\n"
                  << "        \"name_query_error\": " << item.source_name_error << ",\n"
                  << "        \"adapter_name_query_error\": " << item.source_adapter_name_error << "\n"
                  << "      },\n"
                  << "      \"target\": {\n"
                  << "        \"adapter_luid\": \"" << luid_string(target.adapterId) << "\",\n"
                  << "        \"target_id\": " << target.id << ",\n"
                  << "        \"monitor_friendly_name\": \"" << json_escape(wide_to_utf8(item.target_friendly_name)) << "\",\n"
                  << "        \"monitor_device_path\": \"" << json_escape(wide_to_utf8(item.target_device_path)) << "\",\n"
                  << "        \"adapter_device_path\": \"" << json_escape(wide_to_utf8(item.target_adapter_path)) << "\",\n"
                  << "        \"output_technology\": " << static_cast<int>(target.outputTechnology) << ",\n"
                  << "        \"output_technology_name\": \"" << output_technology_name(target.outputTechnology) << "\",\n"
                  << "        \"rotation\": " << static_cast<int>(target.rotation) << ",\n"
                  << "        \"scaling\": " << static_cast<int>(target.scaling) << ",\n"
                  << "        \"refresh_rate_hz\": ";
        if (target.refreshRate.Denominator == 0) {
            std::cout << "null,\n";
        } else {
            const double refresh = static_cast<double>(target.refreshRate.Numerator) /
                                   static_cast<double>(target.refreshRate.Denominator);
            std::cout << std::fixed << std::setprecision(3) << refresh
                      << std::defaultfloat << ",\n";
        }
        std::cout << "        \"target_available\": "
                  << (target.targetAvailable ? "true" : "false") << ",\n"
                  << "        \"status_flags\": " << target.statusFlags << ",\n"
                  << "        \"name_query_error\": " << item.target_name_error << ",\n"
                  << "        \"adapter_name_query_error\": " << item.target_adapter_name_error << "\n"
                  << "      }\n"
                  << "    }";
    }
    if (!paths.empty()) {
        std::cout << "\n  ";
    }
    std::cout << "],\n"
              << "  \"interpretation\": \"Active Windows desktop source-to-target paths only. Source and target adapter LUIDs describe the operating-system display topology; they do not identify the GPU rendering an arbitrary application window, QEMU's renderer, or the laptop's internal MUX wiring.\"\n"
              << "}\n";
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
        std::cout << "Usage: ff-gpu-display-topology-probe --json\n";
        return 0;
    }
    if (argc != 2 || std::string_view(argv[1]) != "--json") {
        std::cerr << "Usage: ff-gpu-display-topology-probe --json\n";
        return 2;
    }

    std::vector<DISPLAYCONFIG_PATH_INFO> paths;
    const LONG result = capture_paths(paths);
    if (result != ERROR_SUCCESS) {
        std::cerr << "QueryDisplayConfig failed with Win32 error " << result
                  << ". A console desktop session and a WDDM display driver may be required.\n";
        return 1;
    }

    print_json(enrich_paths(paths));
    return 0;
}
