/*
 * test_tok.c - tests for the tokenizer
 */
 #include <limits.h>
 #include <stdio.h>
 #include <string.h>

 #include "csvclean.h"
 #include "test_macro.h"
 #include "../src/lib/tokenizer.h"

static int failures;


int main(void)
{
    failures = 0;

    if(failures != 0) {
        fprintf(stderr, "%d check(s) failed\n", failures);
        return 1;
    }
    return 0;
}
