#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <dxgi1_2.h>
#include "../common/capture_metadata.h"

#include <cstdint>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

struct AdapterInfo {
    UINT index = 0;
    std::wstring description;
    UINT vendor_id = 0;
    UINT device_id = 0;
    UINT subsystem_id = 0;
    UINT revision = 0;
    LUID luid{};
    std::uint64_t dedicated_video_memory = 0;
    std::uint64_t dedicated_system_memory = 0;
    std::uint64_t shared_system_memory = 0;
    UINT attached_output_count = 0;
    bool software = false;
};

std::string wide_to_utf8(const std::wstring& value) {
    if (value.empty()) {
        return {};
    }

    const int required = WideCharToMultiByte(
        CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (required <= 0) {
        return "<description conversion failed>";
    }

    std::string converted(static_cast<std::size_t>(required), '\0');
    const int written = WideCharToMultiByte(
        CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), converted.data(), required,
        nullptr, nullptr);
    if (written != required) {
        return "<description conversion failed>";
    }
    return converted;
}

std::string vendor_name(UINT vendor_id) {
    switch (vendor_id) {
    case 0x10DE:
        return "NVIDIA";
    case 0x1002:
    case 0x1022:
        return "AMD";
    case 0x8086:
        return "Intel";
    case 0x1414:
        return "Microsoft";
    default:
        return "Other";
    }
}

std::string luid_string(const LUID& luid) {
    std::ostringstream stream;
    stream << "0x" << std::uppercase << std::hex << std::setfill('0')
           << std::setw(8) << static_cast<std::uint32_t>(luid.HighPart)
           << ":0x" << std::setw(8) << luid.LowPart;
    return stream.str();
}

std::string json_escape(std::string_view input) {
    std::ostringstream escaped;
    for (const unsigned char ch : input) {
        switch (ch) {
        case '"':
            escaped << "\\\"";
            break;
        case '\\':
            escaped << "\\\\";
            break;
        case '\b':
            escaped << "\\b";
            break;
        case '\f':
            escaped << "\\f";
            break;
        case '\n':
            escaped << "\\n";
            break;
        case '\r':
            escaped << "\\r";
            break;
        case '\t':
            escaped << "\\t";
            break;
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

HRESULT count_attached_outputs(IDXGIAdapter1* adapter, UINT& count) {
    count = 0;
    for (UINT output_index = 0;; ++output_index) {
        IDXGIOutput* output = nullptr;
        const HRESULT result = adapter->EnumOutputs(output_index, &output);
        if (result == DXGI_ERROR_NOT_FOUND) {
            return S_OK;
        }
        if (FAILED(result)) {
            return result;
        }

        DXGI_OUTPUT_DESC description{};
        const HRESULT desc_result = output->GetDesc(&description);
        if (SUCCEEDED(desc_result) && description.AttachedToDesktop) {
            ++count;
        }
        output->Release();

        if (FAILED(desc_result)) {
            return desc_result;
        }
    }
}

HRESULT enumerate_adapters(std::vector<AdapterInfo>& adapters) {
    IDXGIFactory1* factory = nullptr;
    HRESULT result = CreateDXGIFactory1(
        __uuidof(IDXGIFactory1),
        reinterpret_cast<void**>(&factory));
    if (FAILED(result)) {
        return result;
    }

    for (UINT index = 0;; ++index) {
        IDXGIAdapter1* adapter = nullptr;
        result = factory->EnumAdapters1(index, &adapter);
        if (result == DXGI_ERROR_NOT_FOUND) {
            result = S_OK;
            break;
        }
        if (FAILED(result)) {
            break;
        }

        DXGI_ADAPTER_DESC1 description{};
        result = adapter->GetDesc1(&description);
        if (FAILED(result)) {
            adapter->Release();
            break;
        }

        AdapterInfo info;
        info.index = index;
        info.description = description.Description;
        info.vendor_id = description.VendorId;
        info.device_id = description.DeviceId;
        info.subsystem_id = description.SubSysId;
        info.revision = description.Revision;
        info.luid = description.AdapterLuid;
        info.dedicated_video_memory =
            static_cast<std::uint64_t>(description.DedicatedVideoMemory);
        info.dedicated_system_memory =
            static_cast<std::uint64_t>(description.DedicatedSystemMemory);
        info.shared_system_memory =
            static_cast<std::uint64_t>(description.SharedSystemMemory);
        info.software =
            (description.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0;

        result = count_attached_outputs(adapter, info.attached_output_count);
        adapter->Release();
        if (FAILED(result)) {
            break;
        }
        adapters.push_back(std::move(info));
    }

    factory->Release();
    return result;
}

void print_human(const std::vector<AdapterInfo>& adapters) {
    std::cout << "FF-GPU Runtime - DXGI adapter inventory\n"
              << "Adapters found: " << adapters.size() << "\n\n";

    for (const auto& adapter : adapters) {
        const double dedicated_gib =
            static_cast<double>(adapter.dedicated_video_memory) /
            (1024.0 * 1024.0 * 1024.0);
        const double shared_gib =
            static_cast<double>(adapter.shared_system_memory) /
            (1024.0 * 1024.0 * 1024.0);

        std::cout << "[" << adapter.index << "] "
                  << wide_to_utf8(adapter.description) << "\n"
                  << "    Vendor: " << vendor_name(adapter.vendor_id)
                  << " (0x" << std::hex << std::uppercase
                  << adapter.vendor_id << "), device: 0x"
                  << adapter.device_id << std::dec << "\n"
                  << "    Adapter LUID: " << luid_string(adapter.luid) << "\n"
                  << "    Type: "
                  << (adapter.software
                          ? "software"
                          : "hardware (integrated/discrete not inferred)")
                  << "\n"
                  << "    Dedicated video memory: " << std::fixed
                  << std::setprecision(2) << dedicated_gib << " GiB\n"
                  << "    Shared system memory: " << shared_gib << " GiB\n"
                  << "    Attached desktop outputs: "
                  << adapter.attached_output_count << "\n\n";
    }

    std::cout << "Note: DXGI enumeration identifies available adapters; it "
                 "does not prove which adapter the emulator renderer uses.\n";
}

void print_json(const std::vector<AdapterInfo>& adapters,
                const ff_gpu::CaptureMetadata& capture_metadata) {
    std::cout << "{\n  \"schema_version\": 1,\n";
    if (!ff_gpu::write_capture_metadata_json(std::cout, capture_metadata)) {
        throw std::runtime_error("could not serialize capture metadata");
    }
    std::cout << "  \"adapters\": [";
    for (std::size_t index = 0; index < adapters.size(); ++index) {
        const auto& adapter = adapters[index];
        if (index != 0) {
            std::cout << ",";
        }
        std::cout << "\n    {\n"
                  << "      \"index\": " << adapter.index << ",\n"
                  << "      \"description\": \""
                  << json_escape(wide_to_utf8(adapter.description)) << "\",\n"
                  << "      \"vendor\": \"" << vendor_name(adapter.vendor_id)
                  << "\",\n"
                  << "      \"vendor_id\": \"0x" << std::hex
                  << std::uppercase << adapter.vendor_id << "\",\n"
                  << "      \"device_id\": \"0x" << adapter.device_id
                  << std::dec << "\",\n"
                  << "      \"subsystem_id\": " << adapter.subsystem_id << ",\n"
                  << "      \"revision\": " << adapter.revision << ",\n"
                  << "      \"adapter_luid\": \"" << luid_string(adapter.luid)
                  << "\",\n"
                  << "      \"adapter_kind\": \""
                  << (adapter.software
                          ? "software"
                          : "hardware (integrated/discrete not inferred)")
                  << "\",\n"
                  << "      \"dedicated_video_memory_bytes\": "
                  << adapter.dedicated_video_memory << ",\n"
                  << "      \"dedicated_system_memory_bytes\": "
                  << adapter.dedicated_system_memory << ",\n"
                  << "      \"shared_system_memory_bytes\": "
                  << adapter.shared_system_memory << ",\n"
                  << "      \"attached_output_count\": "
                  << adapter.attached_output_count << "\n"
                  << "    }";
    }
    if (!adapters.empty()) {
        std::cout << "\n  ";
    }
    std::cout << "]\n}\n";
}

} // namespace

int main(int argc, char* argv[]) {
    bool json_output = false;
    std::optional<std::string> capture_session_id;
    for (int index = 1; index < argc; ++index) {
        const std::string_view argument(argv[index]);
        if (argument == "--json") {
            json_output = true;
        } else if (argument == "--capture-session-id") {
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
        } else {
            std::cerr << "Unknown argument: " << argument << "\n"
                      << "Usage: ff-gpu-adapter-probe [--json] [--capture-session-id ID]\n";
            return 2;
        }
    }

    const ff_gpu::CaptureMetadata capture_metadata =
        ff_gpu::make_capture_metadata(capture_session_id);
    if (capture_metadata.captured_at_utc.empty()) {
        std::cerr << "Could not obtain a UTC capture timestamp.\n";
        return 1;
    }

    std::vector<AdapterInfo> adapters;
    const HRESULT result = enumerate_adapters(adapters);
    if (FAILED(result)) {
        std::cerr << "DXGI adapter enumeration failed: HRESULT=0x"
                  << std::hex << std::uppercase
                  << static_cast<unsigned long>(result) << "\n";
        return 1;
    }

    if (json_output) {
        print_json(adapters, capture_metadata);
    } else {
        print_human(adapters);
    }
    return 0;
}
