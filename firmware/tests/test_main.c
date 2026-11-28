/* test_main.c */ 
#include "tinytest.h"

unsigned tt_checks = 0u;
unsigned tt_fails  = 0u;

int main(void)
{
    test_afe();
    test_spi();
    test_acq();
    test_ring();
    test_proto();
    test_frontend();
    printf("firmware unit tests: %u checks, %u failures\n", tt_checks, tt_fails);
    return (tt_fails == 0u) ? 0 : 1;
}
