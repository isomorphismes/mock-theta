/* The pinned producer invokes cc. Keep every verifier argument and add
 * the native ICK action's required scalar link flag. No stock fallback. */
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char **argv) {
    char *compiler = getenv("MOCK_THETA_HOST_ICK");
    if (!compiler || compiler[0] != '/' || argc < 1) return 2;
    char **args = calloc((size_t)argc + 2, sizeof *args);
    if (!args) return 2;
    args[0] = compiler;
    args[1] = "-fno-link-libatomic";
    for (int n = 1; n < argc; ++n) args[n + 1] = argv[n];
    execv(compiler, args);
    return 127;
}
