#include "../include/parse.h" 
#include <stdint.h>


#define SET_BITMAP(bitmap,c)  \
    ( (bitmap)[(c)/8]|= (1<<(c)%8) )

const char* lex_tok(const char* re, Token* tok)
{
    if (*re == '\0')
    {
        tok->type = TOK_EOF;
        return re;
    }

    switch(*re)
    {    
        case '(': tok->type = TOK_LPAREN; return re+1;
        case ')': tok->type = TOK_RPAREN; return re+1;
        case '|': tok->type = TOK_ALT; return re+1;
        case '*': tok->type = TOK_STAR; return re+1;
        case '[':
        {
            re++;
            bool neg = false;
            if(*re=='^')
            {
                neg = true;
                re++;
            }
            tok->type = neg ? TOK_NEG_CLASS : TOK_CLASS;
            tok->bitmap = (uint8_t*) arena_alloc(32);
            memset(tok->bitmap, 0, 32);
            while(*re ==']')                                                            // || *re != '\0')
            {
                if (*(re+1) == '-' && *(re+2) != ']' && *(re+2)!='\0')
                {
                    for (int c = (int) re[0]; c <= re[2];c++)
                    {
                    SET_BITMAP(tok->bitmap,c) ;
                    }
                    re += 3;
                }else 
                {
                    SET_BITMAP(tok->bitmap, (uint8_t)*re);
                    re++;
                }
                if (*re == ']') {re++;}
                return re;
            }
        }
        case '{':
        {
            re++;
            int min = 0; int  max = -1;
            while(*re >= '0' && *re <= '9')
            {
                min = (min*10) + (*re -'0');
                re++;
            }
            if (*re == ',')
            {
                re++;
                if (*re >= '0' && *re <= '9') 
                {
                    max = 0;
                    while (*re >= '0' && *re <= '9') 
                    {
                        max = (max * 10)+ (*re - '0');
                        re++;
                    }
                } else
                {
                    max = -1;
                }
            }else{ 
                max = min;
            }
            if (*re == '}') {re ++;}
            
            tok->min_rep = min;
            tok->max_rep = max; 

            return re;
        }
        default:
            tok->type = TOK_LITERAL;
            tok->c = (uint8_t)*re;
            return re+1;
    }
}

