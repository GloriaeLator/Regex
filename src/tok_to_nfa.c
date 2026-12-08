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

static NFAFragment regex_to_nfa(const char* regex_str)
{
    Token tokens[MAX_STACK];
    int tok_count = 0;

    const char* ptr = regex_str;
    Token last_tok;
    bool to_concat = false;

    while(*ptr != '\0')
    {
        Token tok;
        if (*ptr == '{')
        {
            Token rep_tok;
            ptr = lex_tok(ptr, &rep_tok);
            continue;
        }

        ptr = lex_tok(ptr,&tok);

        if (to_concat && (tok.type == TOK_LITERAL || 
        tok.type  ==TOK_CLASS || tok.type == TOK_NEG_CLASS 
        || tok.type == TOK_LPAREN))
        {
            Token concat = {.type = TOK_CONCAT};
            tokens[tok_count++] = tok;
        }
        
        tokens[tok_count++] = tok;
        
        to_concat = (tok.type == TOK_LITERAL || tok.type == TOK_CLASS || 
                        tok.type == TOK_NEG_CLASS || tok.type == TOK_RPAREN || 
                        tok.type == TOK_STAR);
    }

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
                frag_stack[++f_top] = star_frag(frag_stack[f_top]); 
                break;
            }
            case TOK_LPAREN:
            {
                op_stack[++o_top] = TOK_LPAREN;
                break;
            }
            case TOK_RPAREN:
            {    while(o_top >= 0 && op_stack[o_top] != TOK_LPAREN)
                    eval_op(op_stack[o_top--],frag_stack,&f_top);
                o_top --;
                break;
            }
            case TOK_ALT:
            case TOK_CONCAT:
                while(o_top >= 0 && precedence(op_stack[o_top]) >= precedence(tok.type))
                    eval_op(op_stack[o_top--], frag_stack,&f_top);
                op_stack[++o_top] = tok.type;
                break;
            default: break;
        }   

    }
    while(o_top >= 0)
        eval_op(op_stack[o_top--], frag_stack, &f_top);

    nfa_graph[frag_stack[f_top].end_state].out1 = -2; //by convention -2 is the exit point
    
    return frag_stack[f_top];
}

