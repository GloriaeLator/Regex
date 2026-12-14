#include "../include/parse.h"
#include "../include/regexcore.h"

#include <stdio.h>

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <pattern> [input...]\n", argv[0]);
        return 1;
    }

    // str to nfa part
    const char* regex_str = argv[1];
    NFAFragment nfa_frag;
    const char* err = NULL;
    if (!regex_to_nfa(regex_str, &nfa_frag, &err)) {
        fprintf(stderr, "%s\n", err);
        _Exit(1);
    }

    // nfa to dfa part
    make_dfa(&nfa_frag);
    min_dfa();

    // dfa to render part
    for (int i = 2; i < argc; i++) {
        if (match_dfa(argv[i])) {
            puts(argv[i]);
        }
    }
}
