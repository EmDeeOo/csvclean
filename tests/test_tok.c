/*
 * test_tok.c - tests for the tokenizer
 */
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "csvclean.h"
#include "test_macro.h"
#include "tokenizer.h"

// Set bufsize to work with twice the value of TOK_BUF_SIZE
#define TEST_TOK_BUF_SIZE   (2 * TOK_BUF_SIZE)

static int failures;

struct test_case {
    const char *pIn;
    const char *pOut;
};

// Array of test cases
//
static struct test_case a_test_cases[] = {
    {"\n",                        "!BL"},                     // blank line
    {"",                           ""},                       // no data
    {"\"\"\n",                    "[]|"},                     // empty quoted field
    {"a,",                        "[a],[]|"},                 // unq+empty+eof
    { "a,b,c",                    "[a],[b],[c]|" },           // all unquoted
    {"\"a\",\"b\",\"c\"",         "[a],[b],[c]|"},            // all quoted
    {"\"a\n",                     "!UQ[a\n]|"},               // unclosed quote
    {"\"a\nb",                    "!UQ[a\nb]|"},              // unclosed with extra
    {"\"a\",b,\"c\"",             "[a],[b],[c]|"},            // mixed
    {"a,\n",                      "[a],[]|"},                 // one plus empty
    {"a,,c",                     "[a],[],[c]|" },            // empty field
    {"a,,c\n",                   "[a],[],[c]|" },            // empty field nl
    {"\"a,b\",c\n",              "[a,b],[c]|" },             // field-sep inside quotes
    {"ab\"cd,e\n",               "!SQ[ab\"cd],[e]|"},        // stray quote
    {"\"He is 5\" tall\",x",     "!SQ!SQ[He is 5\" tall\"],[x]|"},  // stray quote again
    {"\"He said \"\"hi\"\"\",x", "[He said \"hi\"],[x]|"},   // valid use of double quote
    {"\"line 1\nline 2\"",       "[line 1\nline 2]|"},       // newline in quote
    {"\"ab\"xyz,e\nf,g",         "!SQ[ab\"xyz],[e]|[f],[g]|"},  // stray with extras
    {"a\n\nb\n",                 "[a]|!BL[b]|"}              // newline outside quotes
};

static size_t a_len = sizeof(a_test_cases) / sizeof(a_test_cases[0]);


// print_escaped()  -  Helper to display a newline as a glyph
//
static void print_escaped(FILE *stream, const char *s)
{
    int count_x = 0;

    for(;*s;s++) {
        if(*s == '\n')
            fputs("↵", stream);
        else if(*s =='x')
            count_x++;
        else    // we have another character
        {
            if(count_x) {
                if( count_x <= 8) {
                    // Don't abbreviate
                    for(;count_x;count_x--) {
                        fputc('x', stream);
                    }
                } else {
                    fprintf(stream, "{%d*x}", count_x);
                    count_x = 0;
                }
            }
            fputc(*s, stream);
        }
    }
    // might still have count_x x-es
    if(count_x){
        if(count_x<=8) {
            // Don't abbreviate
            for(;count_x;count_x--)
                fputc('x', stream);
        } else {
            fprintf(stream, "{%d*x}", count_x);
        }
    }
}


// Helper to copy the contents of buf into our output string
//
static char *copy_to_buf(char *p, const tok *t, const char c_last)
{
    CHECK(t->len == strlen(t->buf));
    (*p++) = '[';
    memcpy(p, t->buf, t->len);
    p+=t->len;
    (*p++) = ']';
    (*p++) = c_last;
    *p ='\0';

    return p;
}


// write_output()  -    helper to add reported events to the output string
//                      returns number if bytes written
static int write_output(char *dest, const tok *t, tok_event te)
{
    int n_bytes = 0;
    char *p = dest;
    switch(te) {
        case TOK_EV_NONE: break;
        case TOK_EV_FLD_END:
            p = copy_to_buf(p, t, ',');
            break;

        case TOK_EV_REC_END:
            p = copy_to_buf(p, t, '|');
            break;

        case TOK_EV_ERROR:
            (*p++) = '!';
            switch(t->diag_code) {
                // UNCLOSED_QUOTE only comes from tok_finish(): no more input,
                // so the field in buf/len also ends the record.
                case CSVC_DIAG_UNCLOSED_QUOTE:
                    strcpy(p, "UQ"); p+=2;
                    // now treat as TOK_EV_REC_END
                    p = copy_to_buf(p, t, '|');
                    break;
                case CSVC_DIAG_BLANK_LINE:      strcpy(p, "BL"); p+=2; break;
                case CSVC_DIAG_STRAY_QUOTE:     strcpy(p, "SQ"); p+=2; break;
                case CSVC_DIAG_FIELD_TOO_LONG:  strcpy(p, "TL"); p+=2; break;
                default:
                    // No point in making cases for all the diag_codes because
                    // the tokenizer only hands back a handfull
                    strcpy(p, "??"); p+=2;
                    break;
            }
            break;
    }
    n_bytes = (int)(p-dest);
    return n_bytes;
}

// run_test_case()  -   Run a given test case
//
static void run_test_case(const struct test_case *c)
{
    char sReturn[TEST_TOK_BUF_SIZE];  // 2 times TOK_BUF_SIZE

    tok t;
    tok_event te;

    // Start with zero
    sReturn[0] = '\0';

    int n_init_ret = tok_init(&t);
    CHECK(n_init_ret == CSVC_OK);
    if(n_init_ret != CSVC_OK)
        return;

    // Feed every token of c->pIn to the the
    // tokenizer and record its' result
    //
    char *pr = sReturn;
    for(const char *p = c->pIn; *p != '\0'; p++) {
        te = tok_feed(&t, *p);
        pr += write_output(pr, &t, te);
    }

    // Last call tok_finish()
    //
    te = tok_finish(&t);
    write_output(pr, &t, te);

    bool bOk = strcmp(sReturn, c->pOut) == 0 ? true : false;
    if(!bOk) {
        fputs("case : ", stderr);       print_escaped(stderr, c->pIn);
        fputs(" expected: ", stderr);   print_escaped(stderr, c->pOut);
        fputs(" got: ", stderr);        print_escaped(stderr, sReturn);
    }
    CHECK(bOk);

    // Let's see what a second call to tok_finish brings us
    //
    te = tok_finish(&t);
    bOk = (te == TOK_EV_NONE);
    if(!bOk) {
        fputs("2nd tok_finish() on case: ", stderr);     print_escaped(stderr, c->pIn);
        fputs(" returned: ", stderr );
        switch(te){
            // TOK_EV_NONE could/should not happen.  However it is making the
            // compiler happy, and it's usefull for debug to test this section
            // while tokenizer is okay.
            //
            case TOK_EV_NONE:    fputs("TOK_EV_NONE ", stderr); break;
            case TOK_EV_ERROR:   fputs("TOK_EV_ERROR ", stderr); break;
            case TOK_EV_FLD_END: fputs("TOK_EV_FLD_END ", stderr); break;
            case TOK_EV_REC_END: fputs("TOK_EV_REC_END ", stderr); break;
        }
        CHECK(bOk);
    }
}


// fill_ec_buf()  -   helper function to fill the edge-case buffers
//
static char * fill_ec_buf(char *buf, const size_t n, const bool b_field, char c_last )
{
    // field open
    if(b_field)
        (*buf++) = '[';

    // numerous x-es
    memset(buf, 'x', n);
    buf += n;

    // field close
    if(b_field)
        (*buf++) = ']';

    // Last char can be none when writing pIn
    if(c_last)
        (*buf++) = c_last;

    // Terminal string
    *buf = '\0';

    // return
    return buf;
}


// run_edge_cases(); - Run the test cases related to handling the edge of the buffer
//
static void run_edge_cases(void)
{
    size_t len_prefill = sizeof((tok *)0)->buf-1;   // prefill data to reach edge
    struct test_case tc;                            // Our test case
    char   sIn[TEST_TOK_BUF_SIZE];                  // buffers for our test case
    char   sOut[TEST_TOK_BUF_SIZE];
    char   *pIn, *pOut;                             // pointers to hold write pos

    // connect the buffers.
    tc.pIn =  sIn;
    tc.pOut = sOut;

    // =============================================================
    // Test cases:  - in the comments.
    //      PRE-FILL:   stands for len_prefill * 'x'
    //      PRE-FILL-1: stands for (len_prefill - 1) * 'x'
    //      x,a,e,f,g:  stands for a char with that value
    //      , ":        stands for a char comma or double quote

    // For debug purposes, we prefill the sIn and sOut with all
    // '@'  characters. Therefore we cannot use this character
    // in our test cases.
    //


    // ----------------------------------------------------------------
    // test 1:
    //  PRE-FILL - should fit
    //

    // rewind (set) pointers
    pIn =  sIn;
    pOut = sOut;

    // Fill the buffers
    pIn =  fill_ec_buf(pIn, len_prefill, false, '\0');

    pOut = fill_ec_buf(pOut, len_prefill, true, '|');

    run_test_case(&tc);

    // ----------------------------------------------------------------
    // test 2:
    //  PRE-FILL + x - one too many: !TL, len stays at len_prefill
    //

    // rewind pointers
    pIn = sIn;
    pOut = sOut;

    // Fill the in buffer
    pIn = fill_ec_buf(pIn, len_prefill+1, false, '\0');

    // pIn has one too many so we expect tokenizer to not honor that
    // and give is one less to protect it's buffer
    //
    memcpy(pOut, "!TL", 3); pOut+=3;
    pOut = fill_ec_buf(pOut, len_prefill, true, '|');

    run_test_case(&tc);


    // ----------------------------------------------------------------
    // test 3:
    //  PRE-FILL+1 + ," - TL then UQ
    //

    // rewind pointers
    pIn = sIn;
    pOut = sOut;

    // Fill the in-buff
    pIn = fill_ec_buf(pIn, len_prefill+1, false, '\0');
    (*pIn++) = ',';
    (*pIn++) = '"';
    *pIn = '\0';

    // Fill the out-buf, Expected: !TL[{255 x}],!UQ[]|
    //
    memcpy(pOut, "!TL", 3); pOut+=3;
    pOut = fill_ec_buf(pOut, len_prefill, true, ',');
    memcpy(pOut, "!UQ", 3); pOut+=3;

    //Tail end
    memcpy(pOut, "[]|", 4); pOut+=4;
    *pOut = '\0';

    run_test_case(&tc);

    // ----------------------------------------------------------------
    // test 4:
    //  PRE-FILL + " - TL wins over SQ
    //

    // rewind pointers
    pIn = sIn;
    pOut = sOut;

    // Fill the in-buf
    pIn = fill_ec_buf(pIn, len_prefill, false, '\0');
    (*pIn++) = '"';
    *pIn = '\0';

    // Fill the out-buff, Expected: !TL[{255 x}]|
    memcpy(pOut, "!TL", 3); pOut+=3;
    pOut = fill_ec_buf(pOut, len_prefill, true, '|');

    run_test_case(&tc);


    // ----------------------------------------------------------------
    // test 5:
    //  PRE-FILL + xxx - Only one TL reported, other bytes are dropped
    //

    // rewind pointers
    pIn = sIn;
    pOut = sOut;

    // Fill the in-buf
    pIn = fill_ec_buf(pIn, len_prefill + 3, false, '\0');

    // Fill the out-buf, Expected !TL[{255 x}]|
    memcpy(pOut, "!TL", 3); pOut+=3;
    pOut = fill_ec_buf(pOut, len_prefill, true, '|');

    run_test_case(&tc);

    // ----------------------------------------------------------------
    // test 6:
    //  " + PRE-FILL-1 + "a -  the held back " fits a doesn't
    //

    // rewind pointers
    pIn = sIn;
    pOut = sOut;

    // Fill the in-buf
    (*pIn++) = '"';
    pIn = fill_ec_buf(pIn, len_prefill-1, false, '\0');
    memcpy(pIn, "\"a", 2); pIn+=2;
    *pIn = '\0';

    // Fill the out-buf, Expected: !TL[{254 x}"]|
    memcpy(pOut, "!TL", 3); pOut+=3 ;

    // Need to manually add the field brackets ([]) for this case
    (*pOut++) = '[';
    pOut = fill_ec_buf(pOut, len_prefill-1, false, '\0');
    memcpy(pOut, "\"]|", 3); pOut+=3;
    *pOut = '\0';

    run_test_case(&tc);

    // ----------------------------------------------------------------
    // test 7:
    //  " + PRE-FILL + "a",e\nf,g - the held back quote doesn't fit,
    //                              does tokenize recover at the , ?
    //
    // rewind pointers
    pIn = sIn;
    pOut = sOut;

    // Fill the in-buf
    (*pIn++) = '"';
    pIn = fill_ec_buf(pIn, len_prefill, false, '\0');
    memcpy(pIn, "\"a\",e\nf,g", 9); pIn+=9;
    *pIn = '\0';

    // Fill the out-buf, Expected !TL!SQ[{255x}],[e]|[f],[g]|
    memcpy(pOut, "!TL!SQ", 6); pOut+=6;
    pOut = fill_ec_buf(pOut, len_prefill, true, ',');
    memcpy(pOut, "[e]|[f],[g]|", 12); pOut+=12;
    *pOut = '\0';

    run_test_case(&tc);

    return;
}


// ====================================================================================
// int main(void)
//
int main(void)
{
    failures = 0;

    // Run the test cases as defined in the global array a_test_cases
    //
    for(size_t i=0; i<a_len; i++)
        run_test_case(&a_test_cases[i]);

    // Run the buffer edge test cases
    //
    run_edge_cases();


    if(failures != 0) {
        fprintf(stderr, "%d check(s) failed\n", failures);
        return 1;
    }
    return 0;
}
