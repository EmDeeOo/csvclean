/*
 * csvclean.h - public API of libcsvclean
 *
 * libcsvclean reads CSV data as a stream, detects common faults, optionally
 * repairs them, and reports every finding through a diagnostic callback.
 *
 * The library never prints and never exits. Results come back through return
 * codes (csvc_status) and callbacks. All public symbols start with csvc_ or
 * CSVC_.
 */
#ifndef CSVCLEAN_H
#define CSVCLEAN_H

#include <stddef.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(__GNUC__) || defined(__clang__)
#  define CSVC_API       __attribute__((visibility("default")))
#  define CSVC_NODISCARD __attribute__((warn_unused_result))
#else
#  define CSVC_API
#  define CSVC_NODISCARD
#endif

/* ---- Status codes -------------------------------------------------------- */

/* Functions that return int return one of these. */
typedef enum csvc_status {
    CSVC_OK                  =  0,
    CSVC_ERR_INVALID         = -1, /* bad argument or option, or misuse */
    CSVC_ERR_NOMEM           = -2, /* out of memory */
    CSVC_ERR_IO              = -3, /* the input reported a read error */
    CSVC_ERR_ABORTED         = -4, /* a callback asked to stop */
    CSVC_ERR_LIMIT           = -5, /* a configured limit was exceeded */
    CSVC_ERR_NOT_IMPLEMENTED = -6
} csvc_status;

/* ---- Fixes ---------------------------------------------------------------- */

/* Bits for csvc_options.fixes. A fault whose bit is clear is reported as a
 * warning and passed through unchanged. */
enum {
    CSVC_FIX_NONE           = 0,
    CSVC_FIX_BOM            = 1 << 0, /* strip a UTF-8 byte order mark */
    CSVC_FIX_LINE_ENDINGS   = 1 << 1, /* normalise CRLF and lone CR to LF */
    CSVC_FIX_QUOTES         = 1 << 2, /* unclosed, stray, smart, backslash */
    CSVC_FIX_TRAILING_DELIM = 1 << 3, /* drop an empty extra last field */
    CSVC_FIX_WHITESPACE     = 1 << 4, /* trim blanks around unquoted fields */
    CSVC_FIX__END           = 1 << 5, /* not a fix, one past the highest bit */
    CSVC_FIX_ALL            = CSVC_FIX__END - 1 /* all fixes */
};

/* ---- Diagnostics ------------------------------------------------------------ */

typedef enum csvc_severity {
    CSVC_SEV_NOTE,    /* informational; data unchanged */
    CSVC_SEV_FIXED,   /* a fault was found and repaired */
    CSVC_SEV_WARNING, /* a fault was found and left as is */
    CSVC_SEV_ERROR    /* the record could not be interpreted reliably */
} csvc_severity;

/* Codes are stable: new ones are only ever appended. */
typedef enum csvc_diag_code {
    CSVC_DIAG_BOM = 1,
    CSVC_DIAG_MIXED_LINE_ENDINGS,
    CSVC_DIAG_UNCLOSED_QUOTE,
    CSVC_DIAG_STRAY_QUOTE,
    CSVC_DIAG_SMART_QUOTE,
    CSVC_DIAG_BACKSLASH_ESCAPE,
    CSVC_DIAG_SPACE_BEFORE_QUOTE,
    CSVC_DIAG_TRAILING_DELIM,
    CSVC_DIAG_TOO_FEW_FIELDS,
    CSVC_DIAG_TOO_MANY_FIELDS,
    CSVC_DIAG_WHITESPACE,
    CSVC_DIAG_NUL_BYTE,
    CSVC_DIAG_CONTROL_CHAR,
    CSVC_DIAG_INVALID_UTF8,
    CSVC_DIAG_REPEATED_HEADER,
    CSVC_DIAG_BLANK_LINE,
    CSVC_DIAG_FIELD_TOO_LONG,
    CSVC_DIAG__END                   /* Not a code: one past the last */
} csvc_diag_code;

/* Pointers in a diagnostic are valid only during the callback. */
typedef struct csvc_diag {
    csvc_severity  severity;
    csvc_diag_code code;
    size_t         line;          /* 1-based physical input line */
    size_t         record;        /* 1-based record number; header is 1 */
    size_t         field;         /* 1-based; 0 = concerns the whole record */
    const char    *message;       /* human readable, never NULL */
    const char    *original;      /* input bytes before the fix, may be NULL */
    size_t         original_len;
} csvc_diag;

/* ---- Records ------------------------------------------------------------------ */

/* One field of a record. data[len] is always '\0', so data can be used as a C
 * string unless the field itself contains NUL bytes. Valid only during the
 * record callback. */
typedef struct csvc_field {
    const char *data;
    size_t      len;
    int         quoted;  /* nonzero if the field was quoted in the input */
} csvc_field;

/* ---- Options ------------------------------------------------------------------ */

typedef struct csvc_options {
    char     delimiter;      /* field separator; 0 = auto-detect */
    char     quote;          /* quote character; default '"' */
    unsigned fixes;          /* CSVC_FIX_* bits; default CSVC_FIX_NONE */
    int      expect_header;  /* nonzero: first record is a header; default 1 */
    size_t   max_field_size; /* in bytes; 0 = library default (1 MiB) */
} csvc_options;

/* Fill opts with the defaults. Always call this before setting fields, so
 * that code keeps working when fields are added. */
CSVC_API void csvc_options_init(csvc_options *opts);

/* ---- Callbacks ---------------------------------------------------------------- */

/* Called once per record, header included. Return 0 to continue; anything
 * else stops processing and csvc_process returns CSVC_ERR_ABORTED. */
typedef int (*csvc_record_cb)(const csvc_field *fields, size_t nfields,
                              void *user);

/* Called for every finding, in input order. */
typedef void (*csvc_diag_cb)(const csvc_diag *diag, void *user);

/* Read up to len bytes into buf. Return the number of bytes read, 0 at the end
 * of input, or a negative value on error. */
typedef ptrdiff_t (*csvc_read_fn)(void *buf, size_t len, void *user);

/* ---- Context ------------------------------------------------------------------ */

typedef struct csvc_ctx csvc_ctx; /* opaque */

/* Create a context. opts may be NULL for the defaults. On success *out holds
 * the context; on failure *out is NULL. A context processes one input. */
CSVC_API CSVC_NODISCARD int csvc_new(csvc_ctx **out, const csvc_options *opts);
CSVC_API void csvc_free(csvc_ctx *ctx);

CSVC_API void csvc_on_record(csvc_ctx *ctx, csvc_record_cb cb, void *user);
CSVC_API void csvc_on_diag(csvc_ctx *ctx, csvc_diag_cb cb, void *user);

/* Process the whole input. The FILE is read but not closed. */
CSVC_API CSVC_NODISCARD int csvc_process(csvc_ctx *ctx, FILE *in);
CSVC_API CSVC_NODISCARD int csvc_process_fn(csvc_ctx *ctx,
                                            csvc_read_fn read_fn, void *user);

/* ---- Names and version ------------------------------------------------------ */

CSVC_API const char *csvc_strerror(int status);
CSVC_API const char *csvc_diag_name(csvc_diag_code code);  /* "unclosed-quote" */
CSVC_API const char *csvc_severity_name(csvc_severity sev); /* "fixed" */
CSVC_API const char *csvc_version(void);

#ifdef __cplusplus
}
#endif

#endif /* CSVCLEAN_H */
