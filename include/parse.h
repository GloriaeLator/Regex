#ifndef PARSE_H
#define PARSE_H

#include <stdint.h>

typedef enum {
    TOK_LITERAL,      
    TOK_CLASS,  
    TOK_NEG_CLASS,  
    TOK_STAR,
    TOK_REP,        
    TOK_ALT,      
    TOK_CONCAT,  
    TOK_LPAREN, 
    TOK_RPAREN, 
    TOK_EOF,
} TokenType;

typedef struct {
    TokenType type;
    uint8_t c;                
    uint8_t* bitmap;
    int min_rep;
    int max_rep;
    const char* msg;   
} Token;

#define MAX_REP 1000    

const char* lex_tok(const char*, Token*);

#endif


