#include "PRS.hpp"

int main(int argc, char **argv)
{

    INIT_ARGS

    __global_paras.print_change();
    
    Master *S = new Master();
    S->run();
    delete (S);
    return 0;
}