#include "../include/parse.h"
#include "../include/regexcore.h"

#define SET_BITMAP(bitmap,c)  \
    ( (bitmap)[(c)/8]|= (1<<(c)%8) )

#define LEX_ERR(m)  do { tok->msg = (m); return NULL; } while (0)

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
        case '+': tok->type = TOK_REP; tok->min_rep = 1; tok->max_rep = -1; return re+1;
        case '?': tok->type = TOK_REP; tok->min_rep = 0; tok->max_rep = 1; return re+1;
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
            if (*re == ']') {LEX_ERR("empty character class");}
            while(*re != ']' && *re != '\0')
            {
                if (*(re+1) == '-' && *(re+2) != ']' && *(re+2)!='\0')
                {
                    if ((uint8_t) re[0] > (uint8_t) re[2]) {LEX_ERR("invalid range in character class");}
                    for (int c = (uint8_t) re[0]; c <= (uint8_t) re[2];c++)
                    {
                    SET_BITMAP(tok->bitmap,c) ;
                    }
                    re += 3;
                }else
                {
                    SET_BITMAP(tok->bitmap, (uint8_t)*re);
                    re++;
                }
            }
            if (*re != ']') {LEX_ERR("missing ']'");}
            return re + 1;
        }
        case '{':
        {
            re++;
            int min = 0; int  max = -1;
            bool has_min = false; bool has_max = false;
            while(*re >= '0' && *re <= '9')
            {
                min = (min*10) + (*re -'0');
                if (min > MAX_REP) {LEX_ERR("repetition count too large");}
                has_min = true;
                re++;
            }
            if (*re == ',')
            {
                re++;
                if (*re >= '0' && *re <= '9')
                {
                    has_max = true;
                    max = 0;
                    while (*re >= '0' && *re <= '9')
                    {
                        max = (max * 10)+ (*re - '0');
                        if (max > MAX_REP) {LEX_ERR("repetition count too large");}
                        re++;
                    }
                } else
                {
                    max = -1;
                }
            }else{
                max = min;
            }
            if (!has_min && !has_max) {LEX_ERR("empty repetition count");}
            if (*re != '}') {LEX_ERR("missing '}'");}
            re++;
            if (max != -1 && max < min) {LEX_ERR("min repeat is greater than max");}

            tok->type = TOK_REP;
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

