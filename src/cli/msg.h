/*
 * msg.h - coloured status messages for the csvclean CLI
 *
 * msg_error/warn/info/ok print "csvclean: <label>: <text>\n" to stderr.
 */
#ifndef CSVCLEAN_MSG_H
#define CSVCLEAN_MSG_H

#if defined(__GNUC__) || defined(__clang__)
#  define MSG_PRINTF(fmt, args) __attribute__((format(printf, fmt, args)))
#else
#  define MSG_PRINTF(fmt, args)
#endif

enum msg_color { MSG_COLOR_AUTO, MSG_COLOR_ALWAYS, MSG_COLOR_NEVER };

enum msg_style {
    MSG_RESET, MSG_BOLD, MSG_DIM, MSG_RED, MSG_GREEN, MSG_YELLOW, MSG_BLUE
};

/* Decide on colour for stdout and stderr separately. In auto mode a stream
 * gets colour when it is a terminal, NO_COLOR is unset or empty, and TERM is
 * set and not "dumb". Can be called again to change the mode. */
void msg_init(const char *progname, enum msg_color mode);

/* Parse "auto", "always" or "never". Returns 0 on success, -1 otherwise. */
int msg_parse_color(const char *s, enum msg_color *out);

int msg_color_stdout(void);
int msg_color_stderr(void);

/* ANSI SGR sequence for stderr, or "" when stderr has no colour. */
const char *msg_sgr(enum msg_style style);

const char *msg_progname(void);

void msg_error(const char *fmt, ...) MSG_PRINTF(1, 2);
void msg_warn(const char *fmt, ...) MSG_PRINTF(1, 2);
void msg_info(const char *fmt, ...) MSG_PRINTF(1, 2);
void msg_ok(const char *fmt, ...) MSG_PRINTF(1, 2);

#endif /* CSVCLEAN_MSG_H */
