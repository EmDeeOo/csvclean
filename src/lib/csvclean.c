/*
 * csvclean.c - context handling and entry points of libcsvclean
 *
 * Pipeline (see notes/csvclean-handoff.md):
 *   reader -> tokenizer -> record checks -> column rules -> callbacks
 * Only the context and the API surface exist so far.
 */
#include "csvclean.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifndef CSVCLEAN_VERSION
#  define CSVCLEAN_VERSION "unknown"
#endif

#define DEFAULT_MAX_FIELD_SIZE ((size_t)1 << 20)

struct csvc_ctx {
    csvc_options   opts;
    csvc_record_cb record_cb;
    void          *record_user;
    csvc_diag_cb   diag_cb;
    void          *diag_user;
    int            started;
};

/* ---- Options ------------------------------------------------------------- */

void csvc_options_init(csvc_options *opts)
{
    if (opts == NULL)
        return;
    memset(opts, 0, sizeof *opts);
    opts->delimiter      = 0;   /* auto-detect */
    opts->quote          = '"';
    opts->fixes          = CSVC_FIX_NONE;
    opts->expect_header  = 1;
    opts->max_field_size = 0;
}

static int is_line_break(char c)
{
    return c == '\n' || c == '\r';
}

static int options_valid(const csvc_options *o)
{
    if (o->quote == '\0' || is_line_break(o->quote))
        return 0;
    if (is_line_break(o->delimiter))
        return 0;
    if (o->delimiter != '\0' && o->delimiter == o->quote)
        return 0;
    // All unknown bits are rejected by using inverted
    // CSVC_FIX_ALL mask
    if ((o->fixes & ~(unsigned)CSVC_FIX_ALL) != 0)
        return 0;
    return 1;
}

/* ---- Context -------------------------------------------------------------- */

int csvc_new(csvc_ctx **out, const csvc_options *opts)
{
    csvc_options o;
    csvc_ctx *ctx;

    if (out == NULL)
        return CSVC_ERR_INVALID;
    *out = NULL;

    if (opts != NULL)
        o = *opts;
    else
        csvc_options_init(&o);

    if (!options_valid(&o))
        return CSVC_ERR_INVALID;
    if (o.max_field_size == 0)
        o.max_field_size = DEFAULT_MAX_FIELD_SIZE;

    ctx = calloc(1, sizeof *ctx);
    if (ctx == NULL)
        return CSVC_ERR_NOMEM;
    ctx->opts = o;
    *out = ctx;
    return CSVC_OK;
}

void csvc_free(csvc_ctx *ctx)
{
    free(ctx);
}

void csvc_on_record(csvc_ctx *ctx, csvc_record_cb cb, void *user)
{
    if (ctx == NULL)
        return;
    ctx->record_cb   = cb;
    ctx->record_user = user;
}

void csvc_on_diag(csvc_ctx *ctx, csvc_diag_cb cb, void *user)
{
    if (ctx == NULL)
        return;
    ctx->diag_cb   = cb;
    ctx->diag_user = user;
}

/* ---- Processing ------------------------------------------------------------ */

static ptrdiff_t file_read(void *buf, size_t len, void *user)
{
    FILE *f = user;
    size_t n;

    if (len > PTRDIFF_MAX)
        len = PTRDIFF_MAX;
    n = fread(buf, 1, len, f);
    if (n == 0 && ferror(f))
        return -1;
    return (ptrdiff_t)n;
}

int csvc_process(csvc_ctx *ctx, FILE *in)
{
    if (in == NULL)
        return CSVC_ERR_INVALID;
    return csvc_process_fn(ctx, file_read, in);
}

int csvc_process_fn(csvc_ctx *ctx, csvc_read_fn read_fn, void *user)
{
    if (ctx == NULL || read_fn == NULL)
        return CSVC_ERR_INVALID;
    if (ctx->started)
        return CSVC_ERR_INVALID;
    ctx->started = 1;
    (void)user;

    /* TODO: reader -> tokenizer -> record checks -> callbacks. */
    return CSVC_ERR_NOT_IMPLEMENTED;
}

/* ---- Names and version ------------------------------------------------------ */

const char *csvc_strerror(int status)
{
    switch (status) {
    case CSVC_OK:                  return "success";
    case CSVC_ERR_INVALID:         return "invalid argument";
    case CSVC_ERR_NOMEM:           return "out of memory";
    case CSVC_ERR_IO:              return "read error";
    case CSVC_ERR_ABORTED:         return "aborted by callback";
    case CSVC_ERR_LIMIT:           return "limit exceeded";
    case CSVC_ERR_NOT_IMPLEMENTED: return "not implemented yet";
    default:                       return "unknown error";
    }
}

const char *csvc_diag_name(csvc_diag_code code)
{
    switch (code) {
    case CSVC_DIAG_BOM:                return "bom";
    case CSVC_DIAG_MIXED_LINE_ENDINGS: return "mixed-line-endings";
    case CSVC_DIAG_UNCLOSED_QUOTE:     return "unclosed-quote";
    case CSVC_DIAG_STRAY_QUOTE:        return "stray-quote";
    case CSVC_DIAG_SMART_QUOTE:        return "smart-quote";
    case CSVC_DIAG_BACKSLASH_ESCAPE:   return "backslash-escape";
    case CSVC_DIAG_SPACE_BEFORE_QUOTE: return "space-before-quote";
    case CSVC_DIAG_TRAILING_DELIM:     return "trailing-delimiter";
    case CSVC_DIAG_TOO_FEW_FIELDS:     return "too-few-fields";
    case CSVC_DIAG_TOO_MANY_FIELDS:    return "too-many-fields";
    case CSVC_DIAG_WHITESPACE:         return "whitespace";
    case CSVC_DIAG_NUL_BYTE:           return "nul-byte";
    case CSVC_DIAG_CONTROL_CHAR:       return "control-char";
    case CSVC_DIAG_INVALID_UTF8:       return "invalid-utf8";
    case CSVC_DIAG_REPEATED_HEADER:    return "repeated-header";
    case CSVC_DIAG_BLANK_LINE:         return "blank-line";
    case CSVC_DIAG_FIELD_TOO_LONG:     return "field overflows internal buffer";
    case CSVC_DIAG__END:
        break;      /* not a code: fall through to "unknown" */
    }
    return "unknown";
}

const char *csvc_severity_name(csvc_severity sev)
{
    switch (sev) {
    case CSVC_SEV_NOTE:    return "note";
    case CSVC_SEV_FIXED:   return "fixed";
    case CSVC_SEV_WARNING: return "warning";
    case CSVC_SEV_ERROR:   return "error";
    }
    return "unknown";
}

const char *csvc_version(void)
{
    return CSVCLEAN_VERSION;
}
