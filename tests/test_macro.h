/*
 * test_macro.h - macros for the various test files
 *
 *  This file expects that the the caller has included
 *  <strio.h> and define a global "static int failures"
*/
#ifndef TEST_MACRO_H
#define TEST_MACRO_H

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n",                \
                    __FILE__, __LINE__, #cond);                         \
            failures++;                                                 \
        }                                                               \
    } while (0)

#endif /* TEST_MACRO_H */

