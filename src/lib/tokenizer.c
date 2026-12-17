//
// tokenizer.c  Implementation of the tokenizer
//
#include "tokenizer.h"
#include "csvclean.h"
#include <stddef.h>
#include <string.h>


// ========== Helper functions  ======================================= //

// tok_event add_to_field(tok *t, unsigned char byte)
//      add current byte to the next place in buf
//      returns TOK_EV_NONE/TOK_EV_ERROR.  In case
//      of an error, t->diag_code will be set to
//      CSVC_DIAG_FIELD_TOO_LONG
//
static tok_event add_to_field(tok *t, unsigned char byte)
{
    tok_event te = TOK_EV_NONE;

    if( t->len == sizeof(t->buf)-1 ) {
        // Oops, no can do!
        if(!t->b_overflow) {
            t->buf[t->len] = '\0';  // string terminate
            te = TOK_EV_ERROR;
            t->diag_code = CSVC_DIAG_FIELD_TOO_LONG;
            t->b_overflow = true;
        } // else drop byte silently
    } else {
        // We're good.
        t->buf[t->len++] = byte;
        t->buf[t->len] = '\0';      // Keep a null terminated string
    }
    return te;
}

// ========== Tokenizer Implementation ================================ //

// int tok_init(tok *t )
//
//    Initializes tok, return CSVC_OK / CSVC_ERR_...
//
int tok_init(tok *t)
{
    // t should be an initalized object
    //
    if( t == NULL )
        return CSVC_ERR_INVALID;

    // Set all to zero
    memset(t,0, sizeof(*t));

    // memset has no error return
    return CSVC_OK;
}


// tok_event tok_feed(tok *t, unsigned char byte);
//
//    tokenize a byte, return tok_event
//
tok_event tok_feed(tok *t, unsigned char byte)
{
    tok_event    te = TOK_EV_NONE;

    // Check for valid t
    //
    if(t == NULL)
        return TOK_EV_ERROR;        // Can't set diag code, because we have no tok


    // reset len, buf, b_overflow  in state 0 and 1 before we do anything else
    //
    if( t->state == TOK_ST_START_REC || t->state == TOK_ST_START_FLD ) {
        t->len = (size_t)0;
        t->buf[0] = '\0';
        t->b_overflow = false;
    }

    // actions taken depends on the current state.
    // the case <END-OF-INPUT> from the table is
    // handled in tok_finish()
    //
    switch (t->state) {
        // 0: Start of Record
        //
        case TOK_ST_START_REC:
            switch (byte) {
                // field sep
                case ',':
                    te = TOK_EV_FLD_END;
                    t->state = TOK_ST_START_FLD;
                    break;

                // quote
                case '"':
                    t->state = TOK_ST_QUOT_FLD;
                    break;

                // newline
                case '\n':
                    te = TOK_EV_ERROR;
                    t->diag_code = CSVC_DIAG_BLANK_LINE;
                    t->state = TOK_ST_START_REC;
                    break;

                // other as in a 'normal' character.
                default:
                    te = add_to_field(t,byte);
                    t->state = TOK_ST_UNQ_FLD;
                    break;
            }
            break;

        // 1: Start of field
        //
        case TOK_ST_START_FLD:
            switch (byte) {
                // field sep
                case ',':
                    te = TOK_EV_FLD_END;
                    break;

                // quote
                case '"':
                    t->state = TOK_ST_QUOT_FLD;     // te stays TOK_EV_NONE
                    break;

                // newline
                case '\n':
                    te = TOK_EV_REC_END;
                    t->state = TOK_ST_START_REC;    // Reset
                    break;

                // other
                default:
                    te = add_to_field(t, byte);
                    t->state = TOK_ST_UNQ_FLD;
                    break;
            }
            break;

        // 2: Inside unquoted field
        //
        case TOK_ST_UNQ_FLD:
            switch (byte) {
                // field sep
                case ',':
                    te = TOK_EV_FLD_END;
                    t->state = TOK_ST_START_FLD;
                    break;

                // quote
                case '"':
                    te = add_to_field(t, byte);
                    if( te == TOK_EV_NONE ){
                        te = TOK_EV_ERROR;
                        t->diag_code = CSVC_DIAG_STRAY_QUOTE;
                    } // else te == TOK_EV_ERROR and diag code is set
                    break;

                // newline
                case '\n':
                    te = TOK_EV_REC_END;
                    t->state = TOK_ST_START_REC;        // reset
                    break;

                // other
                default:
                    te = add_to_field(t, byte);         // state remains
                    break;
            }
            break;

        // 3: Inside Quoted field
        //
        case TOK_ST_QUOT_FLD:
            switch (byte) {
                // field sep
                case ',':
                    te = add_to_field(t, byte);         // state remains
                    break;

                // quote
                case '"':
                    t->state = TOK_ST_Q_IN_FLD;
                    break;

                // newline or other
                case '\n':
                default:
                    te = add_to_field(t, byte);
                    break;

            }
            break;

        // 4: Found quote in quoted field
        //
        case TOK_ST_Q_IN_FLD:
            switch (byte) {
                // field sep
                case ',':
                    te = TOK_EV_FLD_END;
                    t->state = TOK_ST_START_FLD;
                    break;

                // quote
                case '"':
                    te = add_to_field(t, byte);
                    t->state = TOK_ST_QUOT_FLD;
                    break;

                // newline
                case '\n':
                    te = TOK_EV_REC_END;
                    t->state = TOK_ST_START_REC;
                    break;

                // other
                default:
                    // We arrived here from state 3, hoping to
                    // read another quote or detect end of field
                    // or end of record.
                    //
                    // Neither occurred, we have stray quote, so
                    // now we need to add the held-back quote from
                    // stage 3 before we add the character.
                    //
                    te = add_to_field(t, '"');
                    if( te == TOK_EV_NONE ) {
                        te = add_to_field(t, byte);
                        if( te == TOK_EV_NONE) {
                            te = TOK_EV_ERROR;
                            t->diag_code = CSVC_DIAG_STRAY_QUOTE;
                        } // else te == TOK_EV_ERROR and diag code is set
                    } // else te == TOK_EV_ERROR and diag code is set
                    t->state = TOK_ST_UNQ_FLD;
                    break;
            }
            break;
    }
    // Let's inform the caller what we found.
    return te;
}

// tok_event tok_finish(tok *t);
//
//    end of input return event caused by <END-OF-INPUT>
//
tok_event tok_finish(tok *t) {
    tok_event    te = TOK_EV_NONE;

    // Check for valid t
    //
    if(t == NULL)
        return TOK_EV_ERROR;        // Can't set diag code, because we have no tok


    // reset len, buf, b_overflow in state 1 before we do anything else
    //
    if( t->state == TOK_ST_START_FLD ) {
        t->len = (size_t)0;
        t->buf[0] = '\0';
        t->b_overflow = false;
    }


    // We're dealing with <END-OF-INPUT>
    //
    switch(t->state) {
        // 0: Start of record
        case TOK_ST_START_REC:
            // Do nothing, we're done
            break;

        // States: 1,2,4
        case TOK_ST_START_FLD:
        case TOK_ST_UNQ_FLD:
        case TOK_ST_Q_IN_FLD:
            te = TOK_EV_REC_END;
            t->state = TOK_ST_START_REC;        // Reset
            break;

        // 3: Inside quoted
        case TOK_ST_QUOT_FLD:
            te = TOK_EV_ERROR;
            t->diag_code = CSVC_DIAG_UNCLOSED_QUOTE;
            t->state = TOK_ST_START_REC;        // Reset
            break;
    }
    return te;
}
