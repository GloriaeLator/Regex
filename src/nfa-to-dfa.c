/*
 * So, I'm writing the pseudo-code for the epsilon function 
 *
 * What does epsilon function does, it does to every path that is present with a epsilon 
 * 
 * So, In my NFA there is only two paths so, it is recursive function with return on base case when the there is the path taken is not epsilon
 * and in general the function should append its node number to a dataset which consistently stores, so a linked list would work in essence, bitset
 * is also another option as the total nodes is limited in my NFA, but it wouldn't be very useful if I were to extend it to larger sets, removing the limit
 * thinking of this, even if the limit is exceeded, I can compile the regex in short into minimized dfa and apply them layer by layer, it would ideally be 
 * faster lmao 
 *
 * fine fine, not getting distracted, we want will go with bitset then, so the recursion returns if it is not there is no epsilon, and if the particular 
 * area is already colored in the bitset. eazy ! 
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

static void set_bit(uint32_t * B, int k) // k is the index
{
    if (k < 0 || k >= MAX_NFA_STATES) {return;}
    B[k/32U] |= UINT32_C(1) << (k%32U);
}
static bool test_bit(const uint32_t * B, int k)
{
    if (k < 0 || k >= MAX_NFA_STATES) {return false;}
    return (((B[k/32U]&(UINT32_C(1) << (k%32U))) >> (k%32U)) == UINT32_C(1) );
}
static void clear_bit(uint32_t *B , int k)
{
    if (k < 0 || k >= MAX_NFA_STATES) {return;}
    B[k/32U] &= ~(UINT32_C(1) << (k%32U)) ;
}


void epsilon_subset(int node, uint32_t * B)
{
   if (node < 0 || node >= nfa_idx) { return; }

   if ( test_bit(B, node) ) { return; }

   set_bit(B, node);
   
   if (nfa_graph[node].type != EDGE_EPSILON ) {return;}

   if (nfa_graph[node].out1 >= 0)
   {
        epsilon_subset(nfa_graph[node].out1, B);      
   }
   if (nfa_graph[node].out2 >= 0)
   {
        epsilon_subset(nfa_graph[node].out2, B);      
   }
}

