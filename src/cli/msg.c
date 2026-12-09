/*
 * msg.c - coloured status messages for the csvclean CLI
 */
#define _POSIX_C_SOURCE 200809L

#include "msg.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *prog = "csvclean";
static int color_out;
static int color_err;

/* SGR codes for stderr; empty strings when colour is off. */
static const char *sgr_reset  = "";
static const char *sgr_bold   = "";
static const char *sgr_dim    = "";
static const char *sgr_red    = "";
static const char *sgr_green  = "";
static const char *sgr_yellow = "";
static const char *sgr_blue   = "";

static int want_color(enum msg_color mode, int fd)
{
    const char *no_color, *term;

    switch (mode) {
    case MSG_COLOR_ALWAYS: return 1;
    case MSG_COLOR_NEVER:  return 0;
    case MSG_COLOR_AUTO:   break;
    }
    no_color = getenv("NO_COLOR");
    if (no_color != NULL && no_color[0] != '\0')
        return 0;
    term = getenv("TERM");
    if (term == NULL || strcmp(term, "dumb") == 0)
        return 0;
    return isatty(fd);
}

void msg_init(const char *progname, enum msg_color mode)
{
    if (progname != NULL)
        prog = progname;
    color_out = want_color(mode, STDOUT_FILENO);
    color_err = want_color(mode, STDERR_FILENO);

    sgr_reset  = color_err ? "\033[0m"  : "";
    sgr_bold   = color_err ? "\033[1m"  : "";
    sgr_dim    = color_err ? "\033[2m"  : "";
    sgr_red    = color_err ? "\033[31m" : "";
    sgr_green  = color_err ? "\033[32m" : "";
    sgr_yellow = color_err ? "\033[33m" : "";
    sgr_blue   = color_err ? "\033[34m" : "";
}

int msg_parse_color(const char *s, enum msg_color *out)
{
    if (strcmp(s, "auto") == 0)
        *out = MSG_COLOR_AUTO;
    else if (strcmp(s, "always") == 0)
        *out = MSG_COLOR_ALWAYS;
    else if (strcmp(s, "never") == 0)
        *out = MSG_COLOR_NEVER;
    else
        return -1;
    return 0;
}

int msg_color_stdout(void) { return color_out; }
int msg_color_stderr(void) { return color_err; }
const char *msg_progname(void) { return prog; }

const char *msg_sgr(enum msg_style style)
{
    switch (style) {
    case MSG_RESET:  return sgr_reset;
    case MSG_BOLD:   return sgr_bold;
    case MSG_DIM:    return sgr_dim;
    case MSG_RED:    return sgr_red;
    case MSG_GREEN:  return sgr_green;
    case MSG_YELLOW: return sgr_yellow;
    case MSG_BLUE:   return sgr_blue;
    }
    return "";
}

static void vmsg(const char *sgr, const char *label, const char *fmt,
                 va_list ap)
{
    fprintf(stderr, "%s: %s%s%s%s: ", prog, sgr_bold, sgr, label, sgr_reset);
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
}

/* sgr is the name of one of the variables above; it is read at call time,
 * so the colour follows the latest msg_init(). */
#define DEFINE_MSG(name, sgr, label)              \
    void name(const char *fmt, ...)               \
    {                                             \
        va_list ap;                               \
        va_start(ap, fmt);                        \
        vmsg(sgr, label, fmt, ap);                \
        va_end(ap);                               \
    }

DEFINE_MSG(msg_error, sgr_red,    "error")
DEFINE_MSG(msg_warn,  sgr_yellow, "warning")
DEFINE_MSG(msg_info,  sgr_blue,   "info")
DEFINE_MSG(msg_ok,    sgr_green,  "ok")
