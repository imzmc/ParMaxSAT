#ifndef _paras_hpp_INCLUDED
#define _paras_hpp_INCLUDED

#include <string>
#include <cstring>
#include <unordered_map>
#include "header.h"

//        name,               type,  short-name, must-need, default, low, high, comments
#define PARAS \
    PARA( cutoff            ,   double   , '\0' ,  false , 5000     , 0  , 1e8    , "Cutoff time") \
    PARA( nThreads          ,   int      , '\0' ,  false , 8        , 1  , 128    , "Thread number") \
    PARA( pool_size         ,   int      , '\0' ,  false , 10       , 0  , 100    , "size of solution pool") \
    PARA( rank_clause       ,   int      , '\0' ,  false , 10       , 0  , 100    , "rank for diff clause")  \
    PARA( fucos             ,   int      , '\0' ,  false , 1        , 0  , 1      , "focus unsat clause")  \
    PARA( div_param         ,   double   , '\0' ,  false , 0.2      , 0  , 1      , "div param")  \
    PARA( m_prop            ,   int      , '\0' ,  false , 1        , 0  , 100    , "mutation prop for ratio")  \
    PARA( m_param           ,   double   , '\0' ,  false , 0.00001  , 0  , 1      , "mutation parameter")  \
    PARA( seed              ,   int      , '\0' ,  false , 0        , 0  , 1000000, "random seed")  \
    PARA( ratio_period      ,   int      , '\0' ,  false , 10000000 , -1 , 1e11   , "Max no improve steps to get ratio from clause ratio pool") \
    PARA( sol_period        ,   int      , '\0' ,  false , 750000   , -1 , 1e11   , "Max no improve steps to get sol from solution pool") \

//            name,   short-name, must-need, default, comments
#define STR_PARAS \
    STR_PARA( instance   , 'i'   ,  true    , "" , ".mps format instance")
    
struct paras 
{
#define PARA(N, T, S, M, D, L, H, C) \
    T N = D;
    PARAS 
#undef PARA

#define STR_PARA(N, S, M, D, C) \
    std::string N = D;
    STR_PARAS
#undef STR_PARA

void parse_args(int argc, char *argv[]);
void print_change();
};

#define INIT_ARGS __global_paras.parse_args(argc, argv);

extern paras __global_paras;

#define OPT(N) (__global_paras.N)

#endif