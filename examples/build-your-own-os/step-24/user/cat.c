/* cat FILE: print a file, reading it a piece at a time. */
#include "syscall.h"

int main(void) {
    char path[64];
    if (args(path, sizeof(path)) <= 0) {
        print("Usage: cat FILE\n");
        return 1;
    }
    int file = open(path, OPEN_READ);
    if (file < 0) {
        print("cat: cannot open ");
        print(path);
        print("\n");
        return 1;
    }
    char buffer[512];
    int64_t n;
    while ((n = read(file, buffer, sizeof(buffer))) > 0) {
        write(buffer, n);               /* to the screen */
    }
    close(file);
    return n < 0 ? 1 : 0;               /* n is 0 at the end, -1 on an error */
}
