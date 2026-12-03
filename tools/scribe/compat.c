// Debian 12's static libstdc++ calls glibc 2.36 arc4random. Kindle 5.20 uses
// glibc 2.35 and provides the same kernel entropy through getentropy.
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
uint32_t arc4random(void) {
    uint32_t value;
    if (getentropy(&value, sizeof value) != 0) abort();
    return value;
}
