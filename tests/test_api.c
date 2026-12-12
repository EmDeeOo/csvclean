/*
 * test_api.c - tests for the libcsvclean API surface
 */
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "csvclean.h"

static int failures;

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n",                \
                    __FILE__, __LINE__, #cond);                         \
            failures++;                                                 \
        }                                                               \
    } while (0)

static void test_options_defaults(void)
{
    csvc_options o;

    memset(&o, 0xAB, sizeof o);
    csvc_options_init(&o);
    CHECK(o.delimiter == 0);
    CHECK(o.quote == '"');
    CHECK(o.fixes == CSVC_FIX_NONE);
    CHECK(o.expect_header == 1);
    CHECK(o.max_field_size == 0);
}

static void test_new_free(void)
{
    csvc_ctx *ctx = (csvc_ctx *)1;
    csvc_options o;

    CHECK(csvc_new(NULL, NULL) == CSVC_ERR_INVALID);

    CHECK(csvc_new(&ctx, NULL) == CSVC_OK);
    CHECK(ctx != NULL);
    csvc_free(ctx);
    csvc_free(NULL);

    csvc_options_init(&o);
    o.delimiter = ';';
    o.fixes = CSVC_FIX_ALL;
    CHECK(csvc_new(&ctx, &o) == CSVC_OK);
    csvc_free(ctx);
}

static void test_invalid_options(void)
{
    csvc_ctx *ctx = (csvc_ctx *)1;   /* bogus not NULL value */
    csvc_options o;

    /* Check for quote as delimiter */
    csvc_options_init(&o);
    o.delimiter = '"';                 /* same as quote */
    CHECK(csvc_new(&ctx, &o) == CSVC_ERR_INVALID);
    CHECK(ctx == NULL);

    /* Check for delimiter is newline */
    csvc_options_init(&o);
    o.delimiter = '\n';
    CHECK(csvc_new(&ctx, &o) == CSVC_ERR_INVALID);

    /* Check for empty quote char */
    csvc_options_init(&o);
    o.quote = '\0';
    CHECK(csvc_new(&ctx, &o) == CSVC_ERR_INVALID);

    /* Check first unknown fix bit */
    csvc_options_init(&o);
    o.fixes = CSVC_FIX__END;
    CHECK(csvc_new(&ctx, &o) == CSVC_ERR_INVALID);

    /* Check highest possible bit */
    csvc_options_init(&o);
    o.fixes = 1u << (sizeof(unsigned) * CHAR_BIT -1 );
    CHECK(csvc_new(&ctx, &o) == CSVC_ERR_INVALID);
}

static void test_process_stub(void)
{
    csvc_ctx *ctx;
    FILE *f = tmpfile();

    CHECK(f != NULL);
    if (f == NULL)
        return;
    fputs("a,b\n1,2\n", f);
    rewind(f);

    CHECK(csvc_new(&ctx, NULL) == CSVC_OK);
    CHECK(csvc_process(NULL, f) == CSVC_ERR_INVALID);
    CHECK(csvc_process(ctx, NULL) == CSVC_ERR_INVALID);
    CHECK(csvc_process_fn(ctx, NULL, NULL) == CSVC_ERR_INVALID);

    /* Replace with real expectations once the tokenizer lands. */
    CHECK(csvc_process(ctx, f) == CSVC_ERR_NOT_IMPLEMENTED);
    /* A context processes one input only. */
    CHECK(csvc_process(ctx, f) == CSVC_ERR_INVALID);

    csvc_free(ctx);
    fclose(f);
}

static void test_names(void)
{
    int code;

    CHECK(strcmp(csvc_strerror(CSVC_OK), "success") == 0);
    for (code = CSVC_ERR_NOT_IMPLEMENTED; code < 0; code++)
        CHECK(strcmp(csvc_strerror(code), "unknown error") != 0);
    CHECK(strcmp(csvc_strerror(12345), "unknown error") == 0);

    for (code = CSVC_DIAG_BOM; code < CSVC_DIAG__END; code++)
        CHECK(strcmp(csvc_diag_name((csvc_diag_code)code), "unknown") != 0);
    CHECK(strcmp(csvc_diag_name(CSVC_DIAG_UNCLOSED_QUOTE),
                 "unclosed-quote") == 0);

    CHECK(strcmp(csvc_severity_name(CSVC_SEV_FIXED), "fixed") == 0);
    CHECK(csvc_version() != NULL && csvc_version()[0] != '\0');
}

int main(void)
{
    test_options_defaults();
    test_new_free();
    test_invalid_options();
    test_process_stub();
    test_names();

    if (failures != 0) {
        fprintf(stderr, "%d check(s) failed\n", failures);
        return 1;
    }
    return 0;
}
