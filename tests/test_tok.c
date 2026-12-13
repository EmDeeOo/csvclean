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
static unsigned char s_in[320];
static unsigned char s_out[320];


static void test_init(void) {
    tok t; CHECK(tok_init(&t) == CSVC_OK);
}

int main(void)
{
    failures = 0;

    test_init();
    if(failures != 0) {
        fprintf(stderr, "%d check(s) failed\n", failures);
        return 1;
    }
    return 0;
}
