#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "../common/capture_metadata.h"

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <limits>
#include <iomanip>
#include <iostream>
#include <optional>
#include <stdexcept>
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

struct WindowContext {
    HWND hwnd = nullptr;
    DWORD process_id = 0;
    std::wstring title;
    std::wstring class_name;
    std::wstring monitor_device_name;
    RECT window_rect{};
    RECT monitor_rect{};
    RECT work_rect{};
    bool visible = false;
    bool primary_monitor = false;
    std::string selection_method;
    std::vector<std::size_t> matched_path_indices;
};

struct WindowSearchContext {
    DWORD process_id = 0;
    HWND best_window = nullptr;
    long long best_area = -1;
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

bool parse_unsigned(std::string_view text, std::uint64_t& value) {
    if (text.empty()) return false;
    int base = 10;
    if (text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
        base = 16;
        text.remove_prefix(2);
        if (text.empty()) return false;
    }
    const auto parsed = std::from_chars(text.data(), text.data() + text.size(), value, base);
    return parsed.ec == std::errc{} && parsed.ptr == text.data() + text.size();
}

BOOL CALLBACK find_process_window(HWND hwnd, LPARAM parameter) {
    auto* search = reinterpret_cast<WindowSearchContext*>(parameter);
    if (search == nullptr || !IsWindowVisible(hwnd) || GetWindow(hwnd, GW_OWNER) != nullptr) return TRUE;
    DWORD process_id = 0;
    GetWindowThreadProcessId(hwnd, &process_id);
    if (process_id != search->process_id) return TRUE;
    RECT rect{};
    if (!GetWindowRect(hwnd, &rect)) return TRUE;
    const long long width = std::max<LONG>(0, rect.right - rect.left);
    const long long height = std::max<LONG>(0, rect.bottom - rect.top);
    const long long area = width * height;
    if (area > search->best_area) {
        search->best_area = area;
        search->best_window = hwnd;
    }
    return TRUE;
}

bool select_process_window(DWORD process_id, HWND& hwnd) {
    WindowSearchContext search;
    search.process_id = process_id;
    EnumWindows(find_process_window, reinterpret_cast<LPARAM>(&search));
    hwnd = search.best_window;
    return hwnd != nullptr;
}

bool capture_window_context(
    HWND hwnd, std::string selection_method,
    const std::vector<DisplayPath>& paths,
    WindowContext& result, std::string& error) {
    if (hwnd == nullptr || !IsWindow(hwnd)) {
        error = "The supplied HWND is not a valid window in this desktop session.";
        return false;
    }
    DWORD process_id = 0;
    if (GetWindowThreadProcessId(hwnd, &process_id) == 0 || process_id == 0) {
        error = "GetWindowThreadProcessId could not resolve the target window.";
        return false;
    }
    RECT window_rect{};
    if (!GetWindowRect(hwnd, &window_rect)) {
        error = "GetWindowRect failed for the target window.";
        return false;
    }
    const HMONITOR monitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    if (monitor == nullptr) {
        error = "MonitorFromWindow could not resolve a monitor for the target window.";
        return false;
    }
    MONITORINFOEXW monitor_info{};
    monitor_info.cbSize = sizeof(monitor_info);
    if (!GetMonitorInfoW(monitor, &monitor_info)) {
        error = "GetMonitorInfoW failed for the target window's monitor.";
        return false;
    }
    result.hwnd = hwnd;
    result.process_id = process_id;
    result.selection_method = std::move(selection_method);
    result.window_rect = window_rect;
    result.monitor_rect = monitor_info.rcMonitor;
    result.work_rect = monitor_info.rcWork;
    result.monitor_device_name = monitor_info.szDevice;
    result.visible = IsWindowVisible(hwnd) != FALSE;
    result.primary_monitor = (monitor_info.dwFlags & MONITORINFOF_PRIMARY) != 0;

    const int title_length = std::max(0, GetWindowTextLengthW(hwnd));
    if (title_length > 0) {
        std::vector<wchar_t> buffer(static_cast<std::size_t>(title_length) + 1, L'\0');
        const int copied = GetWindowTextW(hwnd, buffer.data(), static_cast<int>(buffer.size()));
        if (copied > 0) result.title.assign(buffer.data(), static_cast<std::size_t>(copied));
    }
    wchar_t class_buffer[256]{};
    const int class_length = GetClassNameW(hwnd, class_buffer, 256);
    if (class_length > 0) result.class_name.assign(class_buffer, static_cast<std::size_t>(class_length));

    for (std::size_t index = 0; index < paths.size(); ++index) {
        const auto& source_name = paths[index].source_name;
        if (!source_name.empty() &&
            _wcsicmp(source_name.c_str(), result.monitor_device_name.c_str()) == 0) {
            result.matched_path_indices.push_back(index);
        }
    }
    return true;
}

bool create_self_test_window(HWND& hwnd) {
    hwnd = CreateWindowExW(0, L"STATIC", L"FF-GPU display topology self-test",
        WS_POPUP, 0, 0, 64, 64, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    return hwnd != nullptr;
}

void print_rect_json(const RECT& rect) {
    std::cout << "{\"left\":" << rect.left << ",\"top\":" << rect.top
              << ",\"right\":" << rect.right << ",\"bottom\":" << rect.bottom << "}";
}

void print_window_json(const WindowContext& window) {
    const std::string status = window.matched_path_indices.empty()
        ? "no_active_path_matches_window_monitor" : "matched_active_display_path";
    std::cout << "  \"window_context\": {\n"
              << "    \"selection_method\": \"" << window.selection_method << "\",\n"
              << "    \"hwnd\": \"0x" << std::uppercase << std::hex
              << reinterpret_cast<std::uintptr_t>(window.hwnd) << std::dec << "\",\n"
              << "    \"process_id\": " << window.process_id << ",\n"
              << "    \"window_title\": \"" << json_escape(wide_to_utf8(window.title)) << "\",\n"
              << "    \"window_class\": \"" << json_escape(wide_to_utf8(window.class_name)) << "\",\n"
              << "    \"window_visible\": " << (window.visible ? "true" : "false") << ",\n"
              << "    \"window_rect\": ";
    print_rect_json(window.window_rect);
    std::cout << ",\n    \"monitor\": {\n"
              << "      \"gdi_device_name\": \"" << json_escape(wide_to_utf8(window.monitor_device_name)) << "\",\n"
              << "      \"monitor_rect\": ";
    print_rect_json(window.monitor_rect);
    std::cout << ",\n      \"work_area_rect\": ";
    print_rect_json(window.work_rect);
    std::cout << ",\n      \"is_primary\": " << (window.primary_monitor ? "true" : "false") << "\n"
              << "    },\n"
              << "    \"monitor_selection_policy\": \"MonitorFromWindow_largest_intersection_or_nearest\",\n"
              << "    \"matched_active_path_count\": " << window.matched_path_indices.size() << ",\n"
              << "    \"matched_active_path_indices\": [";
    for (std::size_t i = 0; i < window.matched_path_indices.size(); ++i) {
        if (i != 0) std::cout << ", ";
        std::cout << window.matched_path_indices[i];
    }
    std::cout << "],\n    \"path_match_status\": \"" << status << "\",\n"
              << "    \"window_render_adapter_luid\": null,\n"
              << "    \"qemu_render_adapter_identity\": \"unresolved\"\n"
              << "  },\n";
}

void print_json(
    const std::vector<DisplayPath>& paths,
    const WindowContext* window_context,
    const ff_gpu::CaptureMetadata& capture_metadata) {
    std::cout << "{\n"
              << "  \"schema_version\": 1,\n"
              << "  \"report_kind\": \"ff-gpu-display-topology\",\n";
    if (!ff_gpu::write_capture_metadata_json(std::cout, capture_metadata)) {
        throw std::runtime_error("could not serialize capture metadata");
    }
    std::cout << "  \"capture_source\": \"QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS)\",\n"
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
    std::cout << "],\n";
    if (window_context != nullptr) print_window_json(*window_context);
    std::cout << "  \"interpretation\": \"Active Windows desktop source-to-target paths only. A window context selects the monitor with the largest intersection with its bounding rectangle (or the nearest monitor when it intersects none) and joins its GDI display name to active source paths. It does not identify the GPU rendering that window or prove physical MUX wiring.\"\n"
              << "}\n";
}

} // namespace

int main(int argc, char* argv[]) {
    bool json_output = false;
    bool self_test = false;
    bool has_pid = false;
    bool has_hwnd = false;
    std::optional<std::string> capture_session_id;
    std::uint64_t requested_value = 0;

    for (int index = 1; index < argc; ++index) {
        const std::string_view argument(argv[index]);
        if (argument == "--help") {
            std::cout << "Usage: ff-gpu-display-topology-probe --json [--pid PID | --hwnd HWND] [--capture-session-id ID]\n"
                      << "       ff-gpu-display-topology-probe --self-test [--json] [--capture-session-id ID]\n";
            return 0;
        }
        if (argument == "--self-test") {
            self_test = true;
            continue;
        }
        if (argument == "--json") {
            json_output = true;
            continue;
        }
        if (argument == "--capture-session-id") {
            if (capture_session_id.has_value() || index + 1 >= argc) {
                std::cerr << "--capture-session-id requires one unique identifier.\n";
                return 2;
            }
            std::string candidate(argv[++index]);
            if (!ff_gpu::valid_capture_session_id(candidate)) {
                std::cerr << "Capture session ID must be 1-64 ASCII letters, digits, '.', '_' or '-', beginning with a letter or digit.\n";
                return 2;
            }
            capture_session_id = std::move(candidate);
            continue;
        }
        if (argument == "--pid" || argument == "--hwnd") {
            if (index + 1 >= argc || has_pid || has_hwnd) {
                std::cerr << "Specify at most one --pid or --hwnd value.\n";
                return 2;
            }
            if (!parse_unsigned(argv[++index], requested_value) || requested_value == 0 ||
                requested_value > std::numeric_limits<std::uintptr_t>::max()) {
                std::cerr << "Invalid or out-of-range window identifier.\n";
                return 2;
            }
            has_pid = argument == "--pid";
            has_hwnd = argument == "--hwnd";
            continue;
        }
        std::cerr << "Unknown argument: " << argument << "\n";
        return 2;
    }

    if (self_test && (has_pid || has_hwnd)) {
        std::cerr << "--self-test cannot be combined with --pid or --hwnd.\\n";
        return 2;
    }

    const ff_gpu::CaptureMetadata capture_metadata =
        ff_gpu::make_capture_metadata(capture_session_id);
    if (capture_metadata.captured_at_utc.empty()) {
        std::cerr << "Could not obtain a UTC capture timestamp.\n";
        return 1;
    }

    std::vector<DISPLAYCONFIG_PATH_INFO> native_paths;
    const LONG topology_result = capture_paths(native_paths);
    if (topology_result != ERROR_SUCCESS) {
        std::cerr << "QueryDisplayConfig failed with Win32 error " << topology_result
                  << ". A console desktop session and a WDDM display driver may be required.\n";
        return 1;
    }
    const auto enriched_paths = enrich_paths(native_paths);

    if (self_test) {
        std::uint64_t parsed_test_value = 0;
        if (!parse_unsigned("0x1234", parsed_test_value) || parsed_test_value != 0x1234 ||
            !parse_unsigned("42", parsed_test_value) || parsed_test_value != 42 ||
            !parse_unsigned("0", parsed_test_value) || parsed_test_value != 0 ||
            parse_unsigned("not-a-pid", parsed_test_value)) {
            std::cerr << "Window selector numeric argument self-test failed.\\n";
            return 1;
        }
        HWND test_window = nullptr;
        if (!create_self_test_window(test_window)) {
            std::cerr << "Could not create a hidden Win32 test window.\n";
            return 1;
        }
        WindowContext test_context;
        std::string error;
        const bool passed = capture_window_context(
            test_window, "self_test", enriched_paths, test_context, error);
        DestroyWindow(test_window);
        if (!passed) {
            std::cerr << "Window targeting self-test failed: " << error << "\n";
            return 1;
        }
        if (json_output) {
            print_json(enriched_paths, &test_context, capture_metadata);
        } else {
            std::cout << "Window targeting APIs passed; monitor="
                      << wide_to_utf8(test_context.monitor_device_name)
                      << "; matched active path(s)="
                      << test_context.matched_path_indices.size() << "\\n";
        }
        return 0;
    }

    if (!json_output) {
        std::cerr << "Usage: ff-gpu-display-topology-probe --json [--pid PID | --hwnd HWND]\n";
        return 2;
    }

    WindowContext window_context;
    const WindowContext* window_context_pointer = nullptr;
    if (has_pid || has_hwnd) {
        HWND target_window = nullptr;
        std::string selection_method;
        if (has_pid) {
            if (requested_value > std::numeric_limits<DWORD>::max() ||
                !select_process_window(static_cast<DWORD>(requested_value), target_window)) {
                std::cerr << "No visible unowned top-level window was found for the supplied PID.\n";
                return 1;
            }
            selection_method = "pid_largest_visible_top_level_window";
        } else {
            target_window = reinterpret_cast<HWND>(
                static_cast<std::uintptr_t>(requested_value));
            selection_method = "explicit_hwnd";
        }
        std::string error;
        if (!capture_window_context(target_window, selection_method,
                                    enriched_paths, window_context, error)) {
            std::cerr << "Window display-path capture failed: " << error << "\n";
            return 1;
        }
        window_context_pointer = &window_context;
    }

    print_json(enriched_paths, window_context_pointer, capture_metadata);
    return 0;
}
