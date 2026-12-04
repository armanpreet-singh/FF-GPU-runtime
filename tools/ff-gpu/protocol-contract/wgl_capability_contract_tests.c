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

    if (failures != 0)
    {
        fprintf(stderr, "%d WGL capability contract check(s) failed\n",
                failures);
        return 1;
    }

    puts("WGL procedure-address and exact extension-token checks passed.");
    return 0;
}
