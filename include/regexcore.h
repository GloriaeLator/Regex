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

typedef enum EdgeType
{
    EDGE_LITERAL, EDGE_EPSILON, EDGE_CLASS, EDGE_NEG_CLASS
} EdgeType;

typedef struct
{
    EdgeType type;
    uint8_t c;
    int out1; 
    int out2;
    uint8_t * bitmap;
}NFANode;

typedef struct
{
    int start_state;
    int end_state;
} NFAFragment;

//global arena array to reduce the heap allocat:wionion and freeing
static uint8_t gbl_arena[AREANA_SIZE]; 
static size_t arena_idx = 0;

static NFANode nfa_graph[MAX_NFA_STATES];
static int nfa_idx = 0; 

//function defintions

void *arena_alloc(size_t);
void arena_reset(void);
int alloc_nfa_node(void);
NFAFragment lit_frag(uint8_t);
NFAFragment clone_frag(NFAFragment);
NFAFragment class_frag(uint8_t *,bool);
NFAFragment alt_frag(NFAFragment,NFAFragment);
NFAFragment join_frag(NFAFragment, NFAFragment);
NFAFragment rep_frag(NFAFragment, int, int);
NFAFragment star_frag(NFAFragment);

#endif

