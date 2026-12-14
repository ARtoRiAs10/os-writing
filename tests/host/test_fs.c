#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "fs.h"

int main(void) {
    char buf[1024];
    memset(buf, 0, sizeof(buf));

    assert(fs_format() == 0);
    assert(fs_mount() == 0);
    assert(!fs_exists("hello.txt"));

    assert(fs_create("hello.txt") == 0);
    assert(fs_exists("hello.txt") == 1);
    assert(fs_create("hello.txt") != 0); /* duplicate rejected */

    const char *msg = "Hello from the host test!";
    assert(fs_write("hello.txt", msg, strlen(msg)) == (int)strlen(msg));
    assert(fs_size("hello.txt") == (int)strlen(msg));

    memset(buf, 0, sizeof(buf));
    int n = fs_read("hello.txt", buf, sizeof(buf));
    assert(n == (int)strlen(msg));
    assert(strcmp(buf, msg) == 0);

    /* single-block limit: writes over 512 bytes are rejected by design */
    char big[601];
    memset(big, 'A', 600); big[600] = '\0';
    assert(fs_create("big.bin") == 0);
    assert(fs_write("big.bin", big, 600) == -1);
    assert(fs_write("big.bin", big, 512) == 512);
    memset(buf, 0, sizeof(buf));
    assert(fs_read("big.bin", buf, sizeof(buf)) == 512);
    assert(memcmp(buf, big, 512) == 0);

    assert(fs_delete("hello.txt") == 0);
    assert(!fs_exists("hello.txt"));
    assert(fs_read("hello.txt", buf, sizeof(buf)) < 0);

    printf("FS TESTS PASSED\n");
    return 0;
}
