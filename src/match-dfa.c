#include "../include/regexcore.h"

/*
 * As usual the agenda of the file will mentioned here
 * This file will effectively contain which makes use
 * of the dfa_states and the dfa_accept that is constructed
 * to match a particular input.
 */

bool match_dfa(const char* input_str) {
    int curr_idx = 0;
    for (const char* c = input_str; *c != '\0'; c++) {
        curr_idx = dfa_traversal[curr_idx][byte_class[(uint8_t) *c]];
        if (curr_idx == -1) {
            return false;
        }
    }
    if (dfa_end[curr_idx]) {
        return true;
    }
    return false;
}
