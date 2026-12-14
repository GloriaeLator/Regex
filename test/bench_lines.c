/*
 * Benchmark driver: counts the lines of FILE that the pattern matches in
 * full, like `grep -xc`. Links the engine without src/main.c.
 * usage: bench_lines <pattern> <file>
 */
#include "../include/parse.h"
#include "../include/regexcore.h"

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: %s <pattern> <file>\n", argv[0]);
        return 2;
    }

    FILE *f = fopen(argv[2], "rb");
    if (!f) { perror(argv[2]); return 2; }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);
    char *buf = malloc((size_t)size + 1);
    if (!buf || fread(buf, 1, (size_t)size, f) != (size_t)size) {
        fputs("read failed\n", stderr);
        return 2;
    }
    fclose(f);
    buf[size] = '\0';

    NFAFragment frag;
    const char *err = NULL;
    if (!regex_to_nfa(argv[1], &frag, &err)) {
        fprintf(stderr, "%s\n", err);
        return 2;
    }
    make_dfa(&frag);
    min_dfa();

    long count = 0;
    char *line = buf, *end = buf + size;
    while (line < end) {
        char *nl = memchr(line, '\n', (size_t)(end - line));
        if (!nl) nl = end;
        *nl = '\0';
        if (match_dfa(line)) count++;
        line = nl + 1;
    }
    printf("%ld\n", count);
    free(buf);
    return 0;
}
