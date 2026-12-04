#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include "../common/capture_metadata.h"

#include <cstdint>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace {

constexpr wchar_t kWindowClass[] = L"FFGpuWglCapabilityProbeWindow";

using GetExtensionsStringArb = const char *(WINAPI *)(HDC);
using GetExtensionsStringExt = const char *(WINAPI *)(void);

struct WglContext {
    HWND window = nullptr;
    HDC dc = nullptr;
    HGLRC context = nullptr;
    bool class_registered = false;
};

struct ProbeResult {
    bool context_available = false;
    std::string context_error;
    std::string extension_source;
    bool extension_string_available = false;
    std::string gl_vendor;
    std::string gl_renderer;
    std::string gl_version;
    std::string extensions;
};

bool valid_wgl_proc(PROC proc)
{
    if (proc == nullptr) {
        return false;
    }
    const auto value = reinterpret_cast<std::intptr_t>(proc);
    return value != 1 && value != 2 && value != 3 && value != -1;
}

std::string json_escape(std::string_view value)
{
    std::ostringstream output;
    for (const unsigned char ch : value) {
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

bool has_extension(std::string_view extensions, std::string_view requested)
{
    std::size_t position = 0;
    while (position < extensions.size()) {
        while (position < extensions.size() &&
               (extensions[position] == ' ' || extensions[position] == '\t' ||
                extensions[position] == '\r' || extensions[position] == '\n')) {
            ++position;
        }
        const std::size_t start = position;
        while (position < extensions.size() &&
               extensions[position] != ' ' && extensions[position] != '\t' &&
               extensions[position] != '\r' && extensions[position] != '\n') {
            ++position;
        }
        if (extensions.substr(start, position - start) == requested) {
            return true;
        }
    }
    return false;
}

std::size_t extension_count(std::string_view extensions)
{
    std::size_t count = 0;
    std::size_t position = 0;
    while (position < extensions.size()) {
        while (position < extensions.size() &&
               (extensions[position] == ' ' || extensions[position] == '\t' ||
                extensions[position] == '\r' || extensions[position] == '\n')) {
            ++position;
        }
        if (position == extensions.size()) {
            break;
        }
        ++count;
        while (position < extensions.size() &&
               extensions[position] != ' ' && extensions[position] != '\t' &&
               extensions[position] != '\r' && extensions[position] != '\n') {
            ++position;
        }
    }
    return count;
}

std::string gl_string(GLenum name)
{
    const auto *value = glGetString(name);
    return value == nullptr ? std::string{} :
                              std::string(reinterpret_cast<const char *>(value));
}

void destroy_context(WglContext& resources)
{
    if (resources.context != nullptr) {
        (void)wglMakeCurrent(nullptr, nullptr);
        (void)wglDeleteContext(resources.context);
        resources.context = nullptr;
    }
    if (resources.dc != nullptr && resources.window != nullptr) {
        (void)ReleaseDC(resources.window, resources.dc);
        resources.dc = nullptr;
    }
    if (resources.window != nullptr) {
        (void)DestroyWindow(resources.window);
        resources.window = nullptr;
    }
    if (resources.class_registered) {
        (void)UnregisterClassW(kWindowClass, GetModuleHandleW(nullptr));
        resources.class_registered = false;
    }
}

bool create_context(WglContext& resources, std::string& error)
{
    WNDCLASSW window_class{};
    window_class.style = CS_OWNDC;
    window_class.lpfnWndProc = DefWindowProcW;
    window_class.hInstance = GetModuleHandleW(nullptr);
    window_class.lpszClassName = kWindowClass;

    if (RegisterClassW(&window_class) == 0) {
        if (GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
            error = "RegisterClassW failed with Win32 error " +
                    std::to_string(GetLastError());
            return false;
        }
    } else {
        resources.class_registered = true;
    }

    resources.window = CreateWindowExW(
        0, kWindowClass, L"FF-GPU WGL capability probe", WS_POPUP,
        0, 0, 1, 1, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (resources.window == nullptr) {
        error = "CreateWindowExW failed with Win32 error " +
                std::to_string(GetLastError());
        destroy_context(resources);
        return false;
    }

    resources.dc = GetDC(resources.window);
    if (resources.dc == nullptr) {
        error = "GetDC failed with Win32 error " +
                std::to_string(GetLastError());
        destroy_context(resources);
        return false;
    }

    PIXELFORMATDESCRIPTOR format{};
    format.nSize = sizeof(format);
    format.nVersion = 1;
    format.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL;
    format.iPixelType = PFD_TYPE_RGBA;
    format.cColorBits = 32;
    format.cDepthBits = 24;
    format.cStencilBits = 8;
    format.iLayerType = PFD_MAIN_PLANE;

    const int pixel_format = ChoosePixelFormat(resources.dc, &format);
    if (pixel_format == 0 || !SetPixelFormat(resources.dc, pixel_format, &format)) {
        error = "ChoosePixelFormat/SetPixelFormat failed with Win32 error " +
                std::to_string(GetLastError());
        destroy_context(resources);
        return false;
    }

    resources.context = wglCreateContext(resources.dc);
    if (resources.context == nullptr) {
        error = "wglCreateContext failed with Win32 error " +
                std::to_string(GetLastError());
        destroy_context(resources);
        return false;
    }
    if (!wglMakeCurrent(resources.dc, resources.context)) {
        error = "wglMakeCurrent failed with Win32 error " +
                std::to_string(GetLastError());
        destroy_context(resources);
        return false;
    }
    return true;
}

ProbeResult run_probe()
{
    ProbeResult result;
    WglContext resources;
    if (!create_context(resources, result.context_error)) {
        return result;
    }

    result.context_available = true;
    result.gl_vendor = gl_string(GL_VENDOR);
    result.gl_renderer = gl_string(GL_RENDERER);
    result.gl_version = gl_string(GL_VERSION);

    const PROC arb_proc = wglGetProcAddress("wglGetExtensionsStringARB");
    if (valid_wgl_proc(arb_proc)) {
        const auto get_extensions =
            reinterpret_cast<GetExtensionsStringArb>(arb_proc);
        const char *extensions = get_extensions(resources.dc);
        if (extensions != nullptr) {
            result.extensions = extensions;
            result.extension_source = "wglGetExtensionsStringARB";
            result.extension_string_available = true;
        }
    }

    if (result.extensions.empty()) {
        const PROC ext_proc = wglGetProcAddress("wglGetExtensionsStringEXT");
        if (valid_wgl_proc(ext_proc)) {
            const auto get_extensions =
                reinterpret_cast<GetExtensionsStringExt>(ext_proc);
            const char *extensions = get_extensions();
            if (extensions != nullptr) {
                result.extensions = extensions;
                result.extension_source = "wglGetExtensionsStringEXT";
                result.extension_string_available = true;
            }
        }
    }

    destroy_context(resources);
    return result;
}

void print_json(const ProbeResult& result,
                const ff_gpu::CaptureMetadata& capture_metadata)
{
    const bool nv_affinity =
        result.context_available &&
        has_extension(result.extensions, "WGL_NV_gpu_affinity");
    const bool amd_association =
        result.context_available &&
        has_extension(result.extensions, "WGL_AMD_gpu_association");

    std::cout
        << "{\n"
        << "  \"schema_version\": 1,\n";
    if (!ff_gpu::write_capture_metadata_json(std::cout, capture_metadata)) {
        throw std::runtime_error("could not serialize capture metadata");
    }
    std::cout
        << "  \"probe\": \"WGL capability inventory\",\n"
        << "  \"context_available\": "
        << (result.context_available ? "true" : "false") << ",\n"
        << "  \"context_error\": ";
    if (result.context_error.empty()) {
        std::cout << "null,\n";
    } else {
        std::cout << "\"" << json_escape(result.context_error) << "\",\n";
    }
    std::cout
        << "  \"extension_source\": \"" << json_escape(result.extension_source) << "\",\n"
        << "  \"wgl_extension_string_available\": "
        << (result.extension_string_available ? "true" : "false") << ",\n"
        << "  \"wgl_extension_count\": " << extension_count(result.extensions) << ",\n"
        << "  \"gl_vendor\": \"" << json_escape(result.gl_vendor) << "\",\n"
        << "  \"gl_renderer\": \"" << json_escape(result.gl_renderer) << "\",\n"
        << "  \"gl_version\": \"" << json_escape(result.gl_version) << "\",\n"
        << "  \"capabilities\": {\n"
        << "    \"wgl_nv_gpu_affinity_advertised\": "
        << (result.extension_string_available ? (nv_affinity ? "true" : "false") : "null") << ",\n"
        << "    \"wgl_amd_gpu_association_advertised\": "
        << (result.extension_string_available ? (amd_association ? "true" : "false") : "null") << "\n"
        << "  },\n"
        << "  \"adapter_selection\": {\n"
        << "    \"applied\": false,\n"
        << "    \"render_adapter_luid\": null,\n"
        << "    \"meaning\": \"This probe creates a default WGL context and only inventories advertised extensions.\"\n"
        << "  }\n"
        << "}\n";
}

void print_human(const ProbeResult& result)
{
    std::cout << "FF-GPU Runtime - WGL capability inventory\n";
    if (!result.context_available) {
        std::cout << "WGL context: unavailable\n"
                  << "Reason: " << result.context_error << "\n";
        return;
    }

    std::cout << "WGL context: available\n"
              << "GL vendor: " << result.gl_vendor << "\n"
              << "GL renderer: " << result.gl_renderer << "\n"
              << "GL version: " << result.gl_version << "\n"
              << "WGL extension source: "
              << (result.extension_source.empty() ? "unavailable" :
                                                    result.extension_source)
              << "\n"
              << "WGL extension string available: "
              << (result.extension_string_available ? "yes" : "no") << "\n"
              << "WGL extensions: " << extension_count(result.extensions) << "\n"
              << "WGL_NV_gpu_affinity advertised: "
              << (!result.extension_string_available ? "unknown (extension string unavailable)" :
                  has_extension(result.extensions, "WGL_NV_gpu_affinity") ? "yes" : "no")
              << "\n"
              << "WGL_AMD_gpu_association advertised: "
              << (!result.extension_string_available ? "unknown (extension string unavailable)" :
                  has_extension(result.extensions, "WGL_AMD_gpu_association") ? "yes" : "no")
              << "\n"
              << "Adapter selection applied: no\n"
              << "Note: GL strings do not provide a DXGI adapter LUID.\n";
}

bool run_self_test()
{
    if (!has_extension("WGL_NV_gpu_affinity WGL_ARB_extensions_string",
                       "WGL_NV_gpu_affinity")) {
        return false;
    }
    if (has_extension("WGL_NV_gpu_affinity WGL_ARB_extensions_string",
                      "WGL_NV_gpu_affinity_extra")) {
        return false;
    }
    if (has_extension("XWGL_NV_gpu_affINITY WGL_ARB_extensions_string",
                      "WGL_NV_gpu_affinity")) {
        return false;
    }
    if (extension_count("  WGL_ONE\tWGL_TWO\nWGL_THREE  ") != 3) {
        return false;
    }
    return true;
}

} // namespace

int main(int argc, char *argv[])
{
    bool json_output = false;
    bool self_test = false;
    std::optional<std::string> capture_session_id;
    for (int index = 1; index < argc; ++index) {
        const std::string_view argument(argv[index]);
        if (argument == "--json") {
            json_output = true;
        } else if (argument == "--self-test") {
            self_test = true;
        } else if (argument == "--capture-session-id") {
            if (capture_session_id.has_value() || index + 1 >= argc) {
                std::cerr << "--capture-session-id requires one unique identifier\n";
                return 2;
            }
            std::string candidate(argv[++index]);
            if (!ff_gpu::valid_capture_session_id(candidate)) {
                std::cerr << "Invalid capture session ID\n";
                return 2;
            }
            capture_session_id = std::move(candidate);
        } else {
            std::cerr << "Usage: ff-gpu-wgl-capability-probe [--json|--self-test] [--capture-session-id ID]\n";
            return 2;
        }
    }

    if (self_test) {
        if (json_output || capture_session_id.has_value()) {
            std::cerr << "--self-test cannot be combined with JSON capture options\n";
            return 2;
        }
        if (!run_self_test()) {
            std::cerr << "WGL extension token self-test failed\n";
            return 1;
        }
        std::cout << "WGL extension token self-test passed\n";
        return 0;
    }

    const ff_gpu::CaptureMetadata capture_metadata =
        ff_gpu::make_capture_metadata(capture_session_id);
    if (capture_metadata.captured_at_utc.empty()) {
        std::cerr << "Could not obtain a UTC capture timestamp\n";
        return 1;
    }

    const ProbeResult result = run_probe();
    if (json_output) {
        print_json(result, capture_metadata);
    } else {
        print_human(result);
    }

    // A valid report is useful even on a headless runner without a usable WGL ICD.
    return 0;
}
