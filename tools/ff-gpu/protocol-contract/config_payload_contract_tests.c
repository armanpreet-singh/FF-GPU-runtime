#include "express-gpu/express_gpu_config_payload.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
static int checks;

static void check(int condition, const char *message)
{
    ++checks;
    if (!condition) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", message);
    }
}

int main(void)
{
    const unsigned char source[] = {
        0x01, 0x24, 0x7f, 0x80, 0xa5, 0xff, 0x00, 0x5a
    };
    unsigned char *copy;

    check(express_gpu_config_payload_copy(NULL, sizeof(source)) == NULL,
          "NULL source is rejected");
    check(express_gpu_config_payload_copy(source, 0) == NULL,
          "zero-sized payload is rejected");

    copy = (unsigned char *)express_gpu_config_payload_copy(
        source, sizeof(source));
    check(copy != NULL, "valid payload is copied");
    if (copy != NULL) {
        check(copy != (const unsigned char *)source, "copy has independent storage");
        check(memcmp(copy, source, sizeof(source)) == 0,
              "copy preserves every source byte");

        copy[0] ^= 0xff;
        check(copy[0] != source[0],
              "mutating copy does not mutate the source");
        check(source[0] == 0x01,
              "source remains unchanged after copy mutation");
        free(copy);
    }

    if (failures != 0) {
        fprintf(stderr, "%d/%d config-payload checks failed\n",
                failures, checks);
        return 1;
    }

    printf("config-payload ownership contract: %d checks passed\n", checks);
    return 0;
}
