/*
 * So, I'm writing the pseudo-code for the epsilon function
 *
 * What does epsilon function does, it does to every path that is present with a epsilon
 *
 * So, In my NFA there is only two paths so, it is recursive function with return on base case when
 * the there is the path taken is not epsilon and in general the function should append its node
 * number to a dataset which consistently stores, so a linked list would work in essence, bitset is
 * also another option as the total nodes is limited in my NFA, but it wouldn't be very useful if I
 * were to extend it to larger sets, removing the limit thinking of this, even if the limit is
 * exceeded, I can compile the regex in short into minimized dfa and apply them layer by layer, it
 * would ideally be faster lmao
 *
 * fine fine, not getting distracted, we want will go with bitset then, so the recursion returns if
 * it is not there is no epsilon, and if the particular area is already colored in the bitset. eazy
 * !
 *
 * PSEUDO_CODE:
 *
 * function (node, *bitmap):
 * if current node_num is present in bitset : return;
 *
 * if edge_type=EDGE_EPSILON: check if out1 >= 0 : then, function(out1_node, *bitmap)
 * check if out2 >= 0 : then, function(out2_node, *bitmap)
 * return;
 *
 */

// #include "../include/parse.h"
#include "../include/regexcore.h"

#include <stdint.h>
#include <string.h>

static void set_bit(uint32_t* B, int k)  // k is the index
{
    if (k < 0 || k >= MAX_NFA_STATES) {
        return;
    }
    B[k / 32U] |= UINT32_C(1) << (k % 32U);
}

static bool test_bit(const uint32_t* B, int k) {
    if (k < 0 || k >= MAX_NFA_STATES) {
        return false;
    }
    return (((B[k / 32U] & (UINT32_C(1) << (k % 32U))) >> (k % 32U)) == UINT32_C(1));
}

/*static void clear_bit(uint32_t *B , int k)
{
    if (k < 0 || k >= MAX_NFA_STATES) {return;}
    B[k/32U] &= ~(UINT32_C(1) << (k%32U)) ;
}
*/

static void epsilon_subset(int node, uint32_t* B) {
    if (node < 0 || node >= nfa_idx) {
        return;
    }

    if (test_bit(B, node)) {
        return;
    }

    set_bit(B, node);

    if (nfa_graph[node].type != EDGE_EPSILON) {
        return;
    }

    if (nfa_graph[node].out1 >= 0) {
        epsilon_subset(nfa_graph[node].out1, B);
    }
    if (nfa_graph[node].out2 >= 0) {
        epsilon_subset(nfa_graph[node].out2, B);
    }
}

static bool check_present(const NFANode* n, uint8_t a) {
    switch (n->type) {
        case EDGE_LITERAL: {
            return (n->c == a);
        }
        case EDGE_CLASS: {
            return (bool)((n->bitmap[a / 8] >> (a % 8)) & 1);
        }
        case EDGE_NEG_CLASS: {
            return (bool)!((n->bitmap[a / 8] >> (a % 8)) & 1);
        }
        default:
            return false;
    }
}

static void move(
    const uint32_t* Source,
    uint8_t chr,
    uint32_t* Target)  // remember Target should be a zeroed, or else it wont traverse properly
{
    for (int s = 0; s < nfa_idx; s++) {
        if (!test_bit(Source, s)) {
            continue;
        }
        const NFANode* node = &nfa_graph[s];
        if (!check_present(node, chr)) {
            continue;
        }
        if (node->out1 >= 0) {
            epsilon_subset(node->out1, Target);
        }
        // if (node->out2 >= 0) {epsilon_subset(node->out2, Target);} // this is never taken because
        // the out2 of non-epsilon edges are sub-zero.
    }
}

// single time byte_class wise grouping
uint8_t byte_class[256];
int nclasses;

static void classifier(void) {
    memset(byte_class, 0, sizeof(byte_class));
    nclasses = 1;

    for (int s = 0; s < nfa_idx; s++) {
        const NFANode* n = &nfa_graph[s];

        // initialize remap[total possible classes][true/false];
        int remap[256][2];
        // re-initalize till old classes, for the current node, test all the chars for true/false of
        // this node.
        for (int i = 0; i < nclasses; i++) {
            remap[i][0] = remap[i][1] = -1;
        }

        int next = 0;
        for (int j = 0; j < 256; j++) {
            int in = (int)check_present(n, (uint8_t)j);
            int* slot = &remap[byte_class[j]][in];
            if (*slot < 0) {
                *slot = next++;
            }
            byte_class[j] = *slot;
        }
        nclasses = next;
    }
}

// class representative
static void represent(uint8_t* repr) {
    for (int b = 255; b >= 0; b--) {
        repr[byte_class[b]] = (uint8_t)b;
    }
}

/*
 * let me take some space to clarify the premise, what we are doing
 * so from the epsilon_subset function, we map presence or absence of
 * every node in the nfa in the subset using, bitsets, that ie, if
 * particular set `k` is present, then, it would be marked 1 at (k/32)th
 * word's (k%32) bit.
 *
 * so, in the dfa, we mark the states visited using a two-dimensional
 * array, so that, each dfa state, is composed of multiple words, where
 * a given number of words represent a particular epsilon pass, i.e
 *
 * for example, (a|b) as regex, then
 *
 *  |0|-E->|1|-a->|2|-E->5;
 *  |0|-E->|3|-b->|4|-E->5;
 *
 * this is the nfa, so during subset construction, we would have
 * D0 (zero_map) = {0,1,3};
 * D1 (after a) = {2.5}; 5 has out1=-2 hence end_state
 * D2 (after b) = {4.5}; same as above, contains end_state
 *
 * so the epsilon_subset would contain
 * sets[0] = D0 = 0b0...001011 = 11;
 * sets[1] = D1 = 0b0...100100 = 34;
 * sets[2] = D2 = 0b0...110000 = 48;
 *
 * so, here one word covers the entire subset, in cases, 2 or 3 or 4 words
 * can be used for a single subset representation. so let that number `zeta`
 *
 * so, the sets, ie dfa_states should be max_dfa_states x zeta.
 * essentially here, one set (as in math) is dfa_states[][zeta];
 *
 * we have two choice, make the zeta fixed, max is 64 (2048/32)
 * or make zeta dynamic wrt nfa_idx, the total active nfa nodes,
 * both are fesible, for now, I'm going with fixed 64 states.
 *
 * In addition, we need to make sure that the previous state has
 * not been attained before or not, if attained, donot make a
 * new state, mark it as the same set.
 *
 * So, we'll have to loop through the current already mapped dfa
 * and check if present. If already present map it down.
 *
 * The basic structure of tranversal map would be uint16_t
 * dfa_tranversal[total_state][nclasses+inst]; (since UINT16_MAX >> 1024) so, here for each node
 * we'll have a column of instruction, each would be the distance to traverse to the next state from
 * the current class. Lets make the specification of instructions,
 * -> One inst to indicate start_state and end_state.
 * -> Others TBD.
 *
 *  thinking again, this instr with byteclass would cause unnecessary locality
 *  which would not benefit, and rather slow down the algorithmn, so I propose
 *  a separate structure for that.
 *  dfa_end[total_state];
 */

uint32_t dfa_states[MAX_DFA_STATES][WORDS_PER_SET];
int16_t dfa_traversal[MAX_DFA_STATES][256];
bool dfa_end[MAX_DFA_STATES];
int dfa_idx;

// implementing the find loop

static int16_t find_or_add(const uint32_t* B, int nfa_end_idx) {
    for (int p = 0; p < dfa_idx; p++) {
        if (memcmp(dfa_states[p], B, sizeof dfa_states[p]) == 0) {
            return (int16_t)p;
        }
    }
    if (dfa_idx >= MAX_DFA_STATES) {
        fputs("Error: Compilation Error, DFA states limit exceeded\n", stderr);
        _Exit(1);
    }
    memcpy(dfa_states[dfa_idx], B, sizeof dfa_states[dfa_idx]);
    dfa_end[dfa_idx] = test_bit(B, nfa_end_idx);
    return (int16_t)dfa_idx++;
}

// empty set

static bool is_empty_set(const uint32_t* T) {
    for (int i = 0; i < WORDS_PER_SET; i++) {
        if (T[i] != 0) {
            return false;
        }
    }
    return true;
}

// dfa construction
void make_dfa(const NFAFragment* Frag) {
    classifier();
    uint8_t class_rep[256];
    represent(class_rep);

    dfa_idx = 0;
    uint32_t start[WORDS_PER_SET] = {0};
    epsilon_subset(Frag->start_state, start);
    find_or_add(start, Frag->end_state);

    for (int d = 0; d < dfa_idx; d++) {
        for (int curr_class = 0; curr_class < nclasses; curr_class++) {
            uint32_t target[WORDS_PER_SET] = {0};
            move(dfa_states[d], class_rep[curr_class], target);
            dfa_traversal[d][curr_class] = is_empty_set(target) ? -1 : find_or_add(target, Frag->end_state);
        }
    }
}
