//
//  tokenizer.h - header file for the tokenizer
//
#ifndef TOKENIZER_H
#define TOKENIZER_H

#include <stddef.h>
#include <stdbool.h>
#include "csvclean.h"           // needed for csvc_diag_code

// Set internal buf size
#define TOK_BUF_SIZE  256


// ========== Data structures ======================================= //
// tok_state:   current state of the tokenizer.
//
typedef enum tok_state {
    TOK_ST_START_REC = 0,        // 0: start of record
    TOK_ST_START_FLD,            // 1: start of field
    TOK_ST_UNQ_FLD,              // 2: inside unquoted field
    TOK_ST_QUOT_FLD,             // 3: inside quoted field
    TOK_ST_Q_IN_FLD              // 4: found quote in quoted field
} tok_state;


// tok_event:    return value from tok_feed
//
typedef enum tok_event {
    TOK_EV_NONE = 0,            // No event occurred
    TOK_EV_FLD_END,             // Field ended
    TOK_EV_REC_END,             // Field and record ended.
    TOK_EV_ERROR                // Error in input detected
                                //    check diag_code
} tok_event;


//  struct tok:  Record holder for tok_feed
//
typedef struct tok {
    tok_state         state;                // Current state
    char              buf[TOK_BUF_SIZE];    // Return TOK_EV_ERROR
                                            //    when: len == sizeof(t->buf)-1
                                            //    and set diag-code to
                                            //    CSVC_DIAG_FIELD_TOO_LONG
    size_t            len;                  // Length of data in buf
    csvc_diag_code    diag_code;            // diag error code, only valid
                                            // after TOK_EV_ERROR
    bool              b_overflow;           // set true after
                                            //    CSVC_DIAG_FIELD_TOO_LONG
} tok;

// ========== Function Headers ======================================= //

// int tok_init(tok *t )
//
//    Initializes tok, return CSVC_OK / CSVC_ERR_...
//
CSVC_NODISCARD int tok_init(tok *t);

// tok_event tok_feed(tok *t, unsigned char byte);
//
//      tokenize a byte, return tok_event. When t is NULL, return will
//      be TOK_EV_ERROR, no diag code can/will be set
//
tok_event tok_feed(tok *t, unsigned char byte);

// tok_event tok_finish(tok *t);
//
//      end of input return event caused by <END-OF-INPUT>. When t is NULL
//      return will be TOK_EV_ERROR, no diag code can/will be set.
//
tok_event tok_finish(tok *t);

#endif // TOKENIZER_H

