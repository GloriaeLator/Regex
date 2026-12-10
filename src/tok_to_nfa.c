#include "../include/parse.h"
#include "../include/regexcore.h"

#define MAX_STACK 1024

static int precedence(TokenType type)
{
    switch (type)
    {
        case TOK_ALT: return 1;
        case TOK_CONCAT: return 2;
        default: return 0;
    }
}
static void eval_op (TokenType op, NFAFragment* frag_stack, int* f_top)
{
    if (op== TOK_CONCAT)
    {
        NFAFragment b = frag_stack[(*f_top)--];
        NFAFragment a = frag_stack[(*f_top)--];
        frag_stack[++(*f_top)] = join_frag(a,b);
    }else if (op==TOK_ALT)
    {
        NFAFragment b = frag_stack[(*f_top)--];
        NFAFragment a = frag_stack[(*f_top)--];
        frag_stack[++(*f_top)] = alt_frag(a,b);
    }
}

#define FAIL(m)  do { *err = (m); return false; } while (0)

// compiles regex_str into *out; on a syntax error returns false and sets *err
static bool regex_to_nfa(const char* regex_str, NFAFragment* out, const char** err)
{
    Token tokens[MAX_STACK];
    int tok_count = 0;
    int depth = 0;

    const char* ptr = regex_str;
    bool to_concat = false; // true when the previous token ended an operand

    while(*ptr != '\0')
    {
        Token tok;
        ptr = lex_tok(ptr,&tok);
        if (ptr == NULL) {FAIL(tok.msg);}

        // checking the token order here keeps the stacks below from ever underflowing
        switch (tok.type)
        {
            case TOK_STAR:
            case TOK_REP:
                if (!to_concat) {FAIL("nothing to repeat");}
                break;
            case TOK_ALT:
                if (!to_concat) {FAIL("missing operand before '|'");}
                break;
            case TOK_LPAREN:
                depth++;
                break;
            case TOK_RPAREN:
                if (depth == 0) {FAIL("unmatched ')'");}
                if (!to_concat) {FAIL("empty group or missing operand before ')'");}
                depth--;
                break;
            default: break;
        }
        if (tok_count + 2 > MAX_STACK) {FAIL("pattern too long");}

        if (to_concat && (tok.type == TOK_LITERAL ||
        tok.type  ==TOK_CLASS || tok.type == TOK_NEG_CLASS
        || tok.type == TOK_LPAREN))
        {
            Token concat = {.type = TOK_CONCAT};
            tokens[tok_count++] = concat;
        }

        tokens[tok_count++] = tok;

        to_concat = (tok.type == TOK_LITERAL || tok.type == TOK_CLASS ||
                        tok.type == TOK_NEG_CLASS || tok.type == TOK_RPAREN ||
                        tok.type == TOK_STAR || tok.type == TOK_REP);
    }
    if (depth != 0) {FAIL("unmatched '('");}
    if (!to_concat) {FAIL("empty pattern or missing operand at the end");}

    NFAFragment frag_stack[MAX_STACK];
    TokenType op_stack[MAX_STACK];

    int f_top = -1;
    int o_top = -1;

    for(int i = 0; i < tok_count; i++)
    {
        Token tok = tokens[i];

        switch (tok.type) 
        {
            case TOK_LITERAL:
            {
                frag_stack[++f_top] = lit_frag(tok.c);
                break;
            }
            case TOK_CLASS:
            {
                frag_stack[++f_top] = class_frag(tok.bitmap, false);
                break;
            }
            case TOK_NEG_CLASS:
            {
                frag_stack[++f_top] = class_frag(tok.bitmap,true);
                break;
            }
            case TOK_STAR:
            {
                frag_stack[f_top] = star_frag(frag_stack[f_top]);
                break;
            }
            case TOK_REP:
            {
                frag_stack[f_top] = rep_frag(frag_stack[f_top], tok.min_rep, tok.max_rep);
                break;
            }
            case TOK_LPAREN:
            {
                op_stack[++o_top] = TOK_LPAREN;
                break;
            }
            case TOK_RPAREN:
            {   while(o_top >= 0 && op_stack[o_top] != TOK_LPAREN)
                {
                    eval_op(op_stack[o_top--],frag_stack,&f_top);
                }o_top --;
                break;
            }
            case TOK_ALT:
            case TOK_CONCAT:
                while(o_top >= 0 && precedence(op_stack[o_top]) >= precedence(tok.type))
                {
                    eval_op(op_stack[o_top--], frag_stack,&f_top);
                }op_stack[++o_top] = tok.type;
                break;
            default: break;
        }   

    }
    while(o_top >= 0)
    {
        eval_op(op_stack[o_top--], frag_stack, &f_top);
    }
    nfa_graph[frag_stack[f_top].end_state].out1 = -2; //by convention -2 is the exit point

    *out = frag_stack[f_top];
    return true;
}

