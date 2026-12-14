#include "../include/regexcore.h"

/*
 * So, the next plan is for dfa minimization
 * the basic algorithm is to loop and find equivalence
 * sets of the dfa_states, this can by looping over
 * the dfa traversal structure.
 *
 * The partition is kept as a plain array: group[s] is the id of the
 * group dfa state s belongs to.
 *
 * Refinement (Moore's algorithm):
 *   start with two groups: {non-accepting}, {accepting}.
 *   each round, every state gets a fingerprint: for each byte class,
 *   the group its transition lands in (DEAD_GROUP for -1).
 *   two states stay together only if they were in the same group
 *   AND have the same fingerprint, since the fingerprint says nothing
 *   about the group a state itself is in.
 *   when a round produces no new group, the partition is stable:
 *   every group is one state of the minimal dfa.
 *
 * Group ids are handed out in order of first appearance while scanning
 * states 0, 1, 2, ...  so old state 0 is always in group 0, and a group
 * id can be used directly as the index of the new dfa state.
 */

#define DEAD_GROUP (-1)  // fingerprint entry for a missing (-1) transition

static void oom(void) {
    fputs("Error: out of memory during DFA minimization\n", stderr);
    _Exit(1);
}

static void fingerprint(const int group[], int dfa_node, int fp[]) {
    for (int c = 0; c < nclasses; c++) {
        const int16_t to = dfa_traversal[dfa_node][c];
        fp[c] = (to < 0) ? DEAD_GROUP : group[to];
    }
}

/*
 * one round: split every group of `group` into `next`.
 * rep[k] is left holding one member (the first) of new group k.
 * returns the number of groups in next.
 */
static int refine_once(const int group[], int next[], int rep[], int* fps) {
    // fingerprints are computed once per round, all against group[]
    for (int s = 0; s < dfa_idx; s++) {
        fingerprint(group, s, &fps[(size_t)s * (size_t)nclasses]);
    }
    const size_t fp_bytes = (size_t)nclasses * sizeof *fps;

    int ngroups = 0;
    for (int s = 0; s < dfa_idx; s++) {
        const int* fp_s = &fps[(size_t)s * (size_t)nclasses];

        int k = 0;
        while (k < ngroups &&
               !(group[rep[k]] == group[s] &&
                 memcmp(fp_s, &fps[(size_t)rep[k] * (size_t)nclasses], fp_bytes) == 0)) {
            k++;
        }
        if (k == ngroups) {  // no matching group yet: s starts a new one
            rep[ngroups++] = s;
        }
        next[s] = k;
    }
    return ngroups;
}

// leaves the stable partition in group[] and one member per group in rep[];
// returns the number of groups
static int refine(int group[], int rep[]) {
    // initial split: accepting vs non-accepting, empty groups left out.
    // state 0's kind gets id 0 so ids stay in first-appearance order
    int ngroups = 1;
    rep[0] = 0;
    for (int s = 0; s < dfa_idx; s++) {
        group[s] = (dfa_end[s] == dfa_end[0]) ? 0 : 1;
        if (group[s] == 1 && ngroups == 1) {
            rep[ngroups++] = s;
        }
    }

    int* next = malloc((size_t)dfa_idx * sizeof *next);
    int* fps = malloc((size_t)dfa_idx * (size_t)nclasses * sizeof *fps);
    if (next == NULL || fps == NULL) {
        oom();
    }

    // groups are only ever split, never merged: same count means nothing split
    for (;;) {
        const int before = ngroups;
        ngroups = refine_once(group, next, rep, fps);
        memcpy(group, next, (size_t)dfa_idx * sizeof *group);
        if (ngroups == before) {
            break;
        }
    }

    free(next);
    free(fps);
    return ngroups;
}

/*
 * Rebuild: every group becomes one state of the new dfa, new index = group id.
 * all states of a group behave the same, so its representative can stand
 * in for it when reading transitions and acceptance.
 * dfa_states (the nfa subsets) is not rebuilt: it only matters while
 * make_dfa runs, and a merged state has no single subset anyway.
 */
void min_dfa(void) {
    if (dfa_idx == 0) {
        return;
    }

    static int group[MAX_DFA_STATES];  // old state -> new state
    static int rep[MAX_DFA_STATES];    // new state -> representative old state

    const int ngroups = refine(group, rep);
    if (ngroups == dfa_idx) {  // already minimal: nothing to rebuild
        return;
    }

    // new rows are built aside first: writing in place would overwrite
    // old rows that later groups still need to read
    int16_t (*trav)[256] = malloc((size_t)ngroups * sizeof *trav);
    bool* end = malloc((size_t)ngroups * sizeof *end);
    if (trav == NULL || end == NULL) {
        oom();
    }

    for (int n = 0; n < ngroups; n++) {
        const int old = rep[n];
        for (int c = 0; c < nclasses; c++) {
            const int16_t to = dfa_traversal[old][c];
            trav[n][c] = (to < 0) ? (int16_t)-1 : (int16_t)group[to];
        }
        end[n] = dfa_end[old];
    }

    for (int n = 0; n < ngroups; n++) {
        memcpy(dfa_traversal[n], trav[n], (size_t)nclasses * sizeof trav[n][0]);
        dfa_end[n] = end[n];
    }
    dfa_idx = ngroups;

    free(trav);
    free(end);
}
