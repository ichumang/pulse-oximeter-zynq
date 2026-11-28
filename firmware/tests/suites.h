/* suites.h - test suites run by test_main.c (public modules; the
 * processing tests are in the core repository). */ 
#ifndef SUITES_H
#define SUITES_H

void test_afe(void);
void test_spi(void);
void test_acq(void);
void test_ring(void);
void test_proto(void);
void test_frontend(void);

#endif /* SUITES_H */
