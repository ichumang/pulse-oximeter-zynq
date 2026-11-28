/* tinytest.h - minimal test harness for host-side firmware tests.
 * Each check carries a requirement ID so that tools/trace.py can build the
 * traceability matrix from the test log.
 */ 
#ifndef TINYTEST_H
#define TINYTEST_H

#include <stdio.h>

extern unsigned tt_checks;
extern unsigned tt_fails;

#define TT_CHECK(req, cond)                                                     \
    do {                                                                        \
        tt_checks++;                                                            \
        if (cond) {                                                             \
            printf("PASS %s %s:%d %s\n", (req), __FILE__, __LINE__, #cond);     \
        } else {                                                                \
            tt_fails++;                                                         \
            printf("FAIL %s %s:%d %s\n", (req), __FILE__, __LINE__, #cond);     \
        }                                                                       \
    } while (0)

#include "suites.h"

#endif /* TINYTEST_H */
