#ifndef REGEXCORE_H
#define REGEXCORE_H

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <sys/types.h>

#define AREANA_SIZE (1024*1024)
#define MAX_NFA_STATES 2048
#define MAX_DFA_STATES 1024
#define WORDS_PER_SET (MAX_NFA_STATES / 32)

typedef enum EdgeType
{
    EDGE_LITERAL, EDGE_EPSILON, EDGE_CLASS, EDGE_NEG_CLASS,
} EdgeType;

typedef struct
{
    uint8_t type;
    uint8_t c;
    int16_t out1;
    int16_t out2;
    uint8_t * bitmap;
}NFANode;

_Static_assert(MAX_NFA_STATES <= INT16_MAX,
        "NFANode out1/out2 are int16_t: MAX_NFA_STATES must fit");

typedef struct
{
    int start_state;
    int end_state;
} NFAFragment;

extern NFANode nfa_graph[MAX_NFA_STATES];
extern int nfa_idx;

extern uint8_t byte_class[256];
extern int nclasses;
extern uint32_t dfa_states[MAX_DFA_STATES][WORDS_PER_SET];
extern bool dfa_end[MAX_DFA_STATES];
extern int16_t dfa_traversal[MAX_DFA_STATES][256];
extern int dfa_idx;

void *arena_alloc(size_t);
void arena_reset(void);
int alloc_nfa_node(void);
void nfa_reset(void);
NFAFragment lit_frag(uint8_t);
NFAFragment clone_frag(NFAFragment);
NFAFragment class_frag(uint8_t *,bool);
NFAFragment alt_frag(NFAFragment,NFAFragment);
NFAFragment join_frag(NFAFragment, NFAFragment);
NFAFragment rep_frag(NFAFragment, int, int);
NFAFragment opt_frag(NFAFragment);
NFAFragment star_frag(NFAFragment);

void make_dfa(const NFAFragment*);
void min_dfa(void);

bool match_dfa(const char *);

#endif

