#include "../include/regexcore.h"

// inspiration from: "https://github.com/sdht0/automata-from-regex"


NFANode nfa_graph[MAX_NFA_STATES];
int nfa_idx = 0;

//global arena array to reduce the heap allocation and freeing
static uint8_t gbl_arena[AREANA_SIZE];
static size_t arena_idx = 0;

// arena allocation instead of calling malloc everytime.
void *arena_alloc(size_t size)
{
    size = (size + 7) & ~7; //not original idea, got it from online
    if ( arena_idx + size > (size_t) AREANA_SIZE)
    {
        fputs("Error: Compilation error, Memory limit exceeded\n", stderr);
        _Exit(1); //exit(1); apparently isn't thread safe, clangd is warning me, lol
    }
    void *ptr = &gbl_arena[arena_idx] ;
    arena_idx += size ;
    return ptr;
}

void arena_reset(void)
{
    arena_idx = 0;
}

int alloc_nfa_node(void)
{
    if (nfa_idx >= MAX_NFA_STATES)
    {
        fputs("Error: Compilation Error, NFA nodes limit exceeded\n", stderr);
        _Exit(1);
    }
    int id = nfa_idx ++;
    nfa_graph[id].type = EDGE_EPSILON;
    nfa_graph[id].c = 0;
    nfa_graph[id].bitmap = NULL;
    nfa_graph[id].out1 = -1;
    nfa_graph[id].out2 = -1;
    return  id;
}

// call before compiling a new pattern
void nfa_reset(void)
{
    nfa_idx = 0;
    arena_reset();
}


NFAFragment lit_frag(uint8_t c)
{
    int start = alloc_nfa_node();
    int end = alloc_nfa_node();
    
    nfa_graph[start].type = EDGE_LITERAL;
    nfa_graph[start].c = c;
    nfa_graph[start].out1 = end;

    NFAFragment fragment = {.start_state = start, .end_state = end};
    return  fragment;
}

NFAFragment class_frag(uint8_t* bitmap,bool negated)
{
    int start = alloc_nfa_node();
    int end = alloc_nfa_node();

    nfa_graph[start].type = negated ? EDGE_NEG_CLASS : EDGE_CLASS;
    nfa_graph[start].bitmap = bitmap;
    nfa_graph[start].out1 = end;

    NFAFragment frag = {.start_state = start, .end_state = end};
    return frag;    
}

static int clone_map[MAX_NFA_STATES];

static int clone_node(int id)
{
    if (id < 0) {return id;} // -1 = no edge, -2 = exit marker: keep as is
    if (clone_map[id] != -1 ) {return clone_map[id];}

    int nw = alloc_nfa_node();
    clone_map[id] = nw;
    nfa_graph[nw].type = nfa_graph[id].type;
    nfa_graph[nw].c = nfa_graph[id].c;
    nfa_graph[nw].bitmap = nfa_graph[id].bitmap;
    nfa_graph[nw].out1 = clone_node(nfa_graph[id].out1);
    nfa_graph[nw].out2 = clone_node(nfa_graph[id].out2);

    return nw;
}

NFAFragment clone_frag(NFAFragment original)
{
    memset(clone_map, -1, sizeof(clone_map));

    NFAFragment copy = 
    {
        .start_state = clone_node(original.start_state),
        .end_state= clone_map[original.end_state], 
    };
    return copy;
}

NFAFragment alt_frag(NFAFragment f1, NFAFragment f2)
{
    int start = alloc_nfa_node();
    int end = alloc_nfa_node();

    nfa_graph[start].type = EDGE_EPSILON;
    nfa_graph[start].out1 = f1.start_state;
    nfa_graph[start].out2 = f2.start_state;
    
    nfa_graph[f1.end_state].type = EDGE_EPSILON;
    nfa_graph[f1.end_state].out1 = end;
    
    nfa_graph[f2.end_state].type = EDGE_EPSILON;
    nfa_graph[f2.end_state].out1 = end;

    NFAFragment frag = { .start_state = start, .end_state = end };
    return frag;
}

NFAFragment join_frag(NFAFragment base, NFAFragment next)
{

    nfa_graph[base.end_state].type = EDGE_EPSILON;
    nfa_graph[base.end_state].out1 = next.start_state;
    nfa_graph[base.end_state].out2 = -1; 
    NFAFragment frag = { .start_state = base.start_state, .end_state = next.end_state };
    
    return frag;
}

NFAFragment opt_frag(NFAFragment f1)
{
    int start = alloc_nfa_node();
    int end = alloc_nfa_node();

    nfa_graph[start].type = EDGE_EPSILON;
    nfa_graph[start].out1 = f1.start_state;
    nfa_graph[start].out2 = end;

    nfa_graph[f1.end_state].type = EDGE_EPSILON;
    nfa_graph[f1.end_state].out1 = end;
    nfa_graph[f1.end_state].out2 = -1;

    NFAFragment frag = { .start_state = start, .end_state = end };
    return frag;
}

NFAFragment star_frag(NFAFragment f1)
{
    int start = alloc_nfa_node();
    int end = alloc_nfa_node();

    nfa_graph[start].type = EDGE_EPSILON;
    nfa_graph[start].out1 = f1.start_state;
    nfa_graph[start].out2 = end;

    nfa_graph[f1.end_state].type = EDGE_EPSILON;
    nfa_graph[f1.end_state].out1 = f1.start_state;
    nfa_graph[f1.end_state].out2 = end;

    NFAFragment frag = {.start_state = start, .end_state = end};
    return frag; 
}


NFAFragment rep_frag(NFAFragment base, int min, int max)
{
    int s = alloc_nfa_node();
    NFAFragment result = { .start_state = s, .end_state = s };

    for (int i = 0; i < min; i++)
    {
        result = join_frag(result, clone_frag(base));
    }

    if (max == -1) 
    {
        return join_frag(result, star_frag(clone_frag(base)));
    }

    for (int i = min; i < max; i++)
    {
        result = join_frag(result, opt_frag(clone_frag(base)));
    }
    return result;
}

// In this e-NFA there is only one type of directed edge from a node, though there might be multiple
// edges of the same type.
