#include "express-gpu/express_gpu_wgl_capabilities.h"

#include <stddef.h>
#include <stdio.h>
#include <stdint.h>

static int failures;

static void check(int condition, const char *name)
{
    if (!condition)
    {
        fprintf(stderr, "FAIL: %s\n", name);
        ++failures;
    }
}

int main(void)
{
    const char *extensions =
        "WGL_ARB_extensions_string  WGL_ARB_pixel_format\t"
        "WGL_ARB_pbuffer\nWGL_EXT_swap_control";

    check(!express_gpu_wgl_proc_address_is_valid((uintptr_t)0),
          "NULL WGL procedure rejected");
    check(!express_gpu_wgl_proc_address_is_valid((uintptr_t)1),
          "WGL sentinel 1 rejected");
    check(!express_gpu_wgl_proc_address_is_valid((uintptr_t)2),
          "WGL sentinel 2 rejected");
    check(!express_gpu_wgl_proc_address_is_valid((uintptr_t)3),
          "WGL sentinel 3 rejected");
    check(!express_gpu_wgl_proc_address_is_valid((uintptr_t)-1),
          "WGL sentinel -1 rejected");
    check(express_gpu_wgl_proc_address_is_valid((uintptr_t)0x1000u),
          "ordinary nonzero WGL procedure address accepted");

    check(express_gpu_wgl_extension_string_has(
              extensions, "WGL_ARB_pixel_format"),
          "exact WGL token found across mixed whitespace");
    check(express_gpu_wgl_extension_string_has(
              extensions, "WGL_ARB_pbuffer"),
          "second WGL token found");
    check(express_gpu_wgl_extension_string_has(
              extensions, "WGL_EXT_swap_control"),
          "last WGL token found");
    check(!express_gpu_wgl_extension_string_has(
              extensions, "WGL_ARB_pixel"),
          "WGL token prefix is not accepted");
    check(!express_gpu_wgl_extension_string_has(
              extensions, "WGL_ARB_pixel_format_extra"),
          "WGL token suffix is not accepted");
    check(!express_gpu_wgl_extension_string_has(
              extensions, "wgl_arb_pixel_format"),
          "WGL token comparison is case-sensitive");
    check(!express_gpu_wgl_extension_string_has(
              extensions, "WGL_ARB_pixel_format WGL_ARB_pbuffer"),
          "extension query must be one token");
    check(!express_gpu_wgl_extension_string_has(
              NULL, "WGL_ARB_pixel_format"),
          "NULL WGL extension string rejected");
    check(!express_gpu_wgl_extension_string_has(
              extensions, NULL),
          "NULL WGL extension name rejected");
    check(!express_gpu_wgl_extension_string_has(
              extensions, ""),
          "empty WGL extension name rejected");
    check(!express_gpu_wgl_extension_string_has(
              "WGL_ARB_pixel_format_extra", "WGL_ARB_pixel_format"),
          "near-match-only WGL string rejected");

    {
        Express_GPU_WGL_Bootstrap_Input input = {
            1, 1, 1, 1, 1, 1, 1, 1, 1
        };
        Express_GPU_WGL_Bootstrap_Result result;

        check(express_gpu_wgl_evaluate_bootstrap(&input, &result),
              "complete WGL bootstrap input is evaluated");
        check(result.startup_ready,
              "all mandatory WGL capability groups enable startup");
        check(result.create_context_attribs_available,
              "advertised ARB context creation plus entry point enables optional path");
        check(!result.legacy_context_fallback,
              "available ARB context creation does not select legacy fallback");
        check(result.swap_control_available,
              "advertised swap control plus entry point enables swap control");

        input.pixel_format_extension_advertised =
            EXPRESS_GPU_WGL_CAPABILITY_ABSENT;
        check(express_gpu_wgl_evaluate_bootstrap(&input, &result) &&
              !result.startup_ready,
              "missing pixel-format extension blocks startup");

        input.pixel_format_extension_advertised =
            EXPRESS_GPU_WGL_CAPABILITY_PRESENT;
        input.pbuffer_extension_advertised =
            EXPRESS_GPU_WGL_CAPABILITY_ABSENT;
        check(express_gpu_wgl_evaluate_bootstrap(&input, &result) &&
              !result.startup_ready,
              "missing pbuffer extension blocks startup");

        input.pbuffer_extension_advertised =
            EXPRESS_GPU_WGL_CAPABILITY_PRESENT;
        input.choose_pixel_format_entrypoint_available = 0;
        check(express_gpu_wgl_evaluate_bootstrap(&input, &result) &&
              !result.startup_ready,
              "missing pixel-format chooser blocks startup");

        input.choose_pixel_format_entrypoint_available = 1;
        input.pbuffer_entrypoints_complete = 0;
        check(express_gpu_wgl_evaluate_bootstrap(&input, &result) &&
              !result.startup_ready,
              "incomplete pbuffer entry-point group blocks startup");

        input.pbuffer_entrypoints_complete = 1;
        input.create_context_extension_advertised =
            EXPRESS_GPU_WGL_CAPABILITY_ABSENT;
        check(express_gpu_wgl_evaluate_bootstrap(&input, &result) &&
              result.startup_ready && !result.create_context_attribs_available &&
              result.legacy_context_fallback,
              "missing optional ARB context extension preserves legacy fallback");

        input.create_context_extension_advertised =
            EXPRESS_GPU_WGL_CAPABILITY_PRESENT;
        input.create_context_attribs_entrypoint_available = 0;
        check(express_gpu_wgl_evaluate_bootstrap(&input, &result) &&
              result.startup_ready && result.legacy_context_fallback,
              "missing optional context-attrib entry point preserves legacy fallback");

        input.create_context_attribs_entrypoint_available = 1;
        input.swap_control_extension_advertised =
            EXPRESS_GPU_WGL_CAPABILITY_ABSENT;
        check(express_gpu_wgl_evaluate_bootstrap(&input, &result) &&
              result.startup_ready && !result.swap_control_available,
              "missing optional swap-control extension does not block startup");

        input.swap_control_extension_advertised =
            EXPRESS_GPU_WGL_CAPABILITY_PRESENT;
        input.swap_control_entrypoint_available = 0;
        check(express_gpu_wgl_evaluate_bootstrap(&input, &result) &&
              result.startup_ready && !result.swap_control_available,
              "missing optional swap-control entry point does not block startup");

        input.extension_string_available = 0;
        check(express_gpu_wgl_evaluate_bootstrap(&input, &result) &&
              !result.startup_ready &&
              result.pixel_format_extension_advertised ==
                  EXPRESS_GPU_WGL_CAPABILITY_UNKNOWN &&
              result.pbuffer_extension_advertised ==
                  EXPRESS_GPU_WGL_CAPABILITY_UNKNOWN &&
              !result.create_context_attribs_available &&
              !result.legacy_context_fallback &&
              !result.swap_control_available,
              "unavailable extension string preserves unknown rather than absent");

        input.extension_string_available = 1;
        input.pixel_format_extension_advertised = 42;
        check(express_gpu_wgl_evaluate_bootstrap(&input, &result) &&
              result.pixel_format_extension_advertised ==
                  EXPRESS_GPU_WGL_CAPABILITY_UNKNOWN &&
              !result.startup_ready,
              "invalid extension state normalizes to unknown and fails closed");

        check(!express_gpu_wgl_evaluate_bootstrap(NULL, &result),
              "NULL bootstrap input rejected");
        check(!express_gpu_wgl_evaluate_bootstrap(&input, NULL),
              "NULL bootstrap result rejected");
    }

    if (failures != 0)
    {
        fprintf(stderr, "%d WGL capability contract check(s) failed\n",
                failures);
        return 1;
    }

    puts("WGL procedure, extension-token and bootstrap-matrix contracts passed.");
    return 0;
}
