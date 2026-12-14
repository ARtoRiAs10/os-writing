#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "util.h"

int main(void) {
    char buf[32];
    char dst[32];

    assert(str_len("") == 0 && str_len("hello") == 5);
    assert(str_cmp("abc", "abc") == 0 && str_cmp("abc", "abd") < 0);
    assert(str_ncmp("abc", "abd", 2) == 0 && str_ncmp("abc", "abd", 3) < 0);

    str_cpy(dst, "copy-me");
    assert(strcmp(dst, "copy-me") == 0);
    str_cat(dst, "!");
    assert(strcmp(dst, "copy-me!") == 0);

    mem_set(dst, 'x', 3);
    assert(dst[0] == 'x' && dst[2] == 'x');
    mem_copy("source!", dst, 7);
    assert(mem_cmp(dst, "source!", 7) == 0);

    int_to_str(0, buf); assert(strcmp(buf, "0") == 0);
    int_to_str(-42, buf); assert(strcmp(buf, "-42") == 0);
    int_to_str(INT_MAX, buf); assert(strcmp(buf, "2147483647") == 0);
    int_to_str(INT_MIN, buf); assert(strcmp(buf, "-2147483648") == 0); /* UB before fix */

    uint_to_hex(0xDEADBEEF, buf); assert(strcmp(buf, "0xDEADBEEF") == 0);

    assert(str_to_int("123") == 123);
    assert(str_to_int("-7") == -7);
    assert(str_to_int("12x") == 12);

    printf("UTIL TESTS PASSED\n");
    return 0;
}
