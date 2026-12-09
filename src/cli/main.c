/*
 * main.c - csvclean command line tool
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "csvclean.h"
#include "msg.h"

enum {
    EXIT_CLEAN   = 0,
    EXIT_ISSUES  = 1,
    EXIT_USAGE   = 2,
    EXIT_RUNTIME = 3
};

enum { OPT_COLOR = 256 };

struct cli {
    const char    *input;      /* NULL or "-" = stdin */
    const char    *output;     /* NULL = stdout */
    int            check;
    int            verbose;
    char           delimiter;  /* 0 = auto-detect */
    enum msg_color color;
};

struct run_stats {
    const char *name;
    int         verbose;
    size_t      records, notes, fixed, warnings, errors;
};

static void usage(FILE *out)
{
    fprintf(out,
        "Usage: %s [OPTION]... [FILE]\n"
        "Check and repair a CSV file. With no FILE, or when FILE is -, read\n"
        "standard input.\n"
        "\n"
        "  -C, --check            report problems only; exit 1 if any are found\n"
        "  -d, --delimiter=CHAR   field separator (default: auto-detect;\n"
        "                         use 'tab' for TAB)\n"
        "  -o, --output=FILE      write the repaired CSV to FILE\n"
        "                         (default: standard output)\n"
        "      --color[=WHEN]     colour diagnostics: auto (default), always,\n"
        "                         never; plain --color means always\n"
        "  -v, --verbose          also show notes and a summary\n"
        "  -h, --help             show this help and exit\n"
        "  -V, --version          show the version and exit\n"
        "\n"
        "Exit status: 0 clean, 1 problems found, 2 usage error, 3 runtime error.\n",
        msg_progname());
}

static void try_help(void)
{
    fprintf(stderr, "Try '%s --help' for more information.\n", msg_progname());
}

/* With a leading ':' in the optstring getopt prints nothing itself. */
static void report_bad_option(char **argv, int c)
{
    const char *prev = argv[optind - 1];
    int prev_long = strncmp(prev, "--", 2) == 0;
    const char *eq;

    if (c == ':') {
        if (prev_long)
            msg_error("option '%s' requires an argument", prev);
        else
            msg_error("option '-%c' requires an argument", optopt);
    } else if (optopt == 0) {
        msg_error("unknown option '%s'", prev);
    } else if (prev_long && (eq = strchr(prev, '=')) != NULL) {
        msg_error("option '%.*s' doesn't allow an argument",
                  (int)(eq - prev), prev);
    } else {
        msg_error("unknown option '-%c'", optopt);
    }
}

static int parse_delimiter(const char *s, char *out)
{
    if (strcmp(s, "tab") == 0 || strcmp(s, "\\t") == 0) {
        *out = '\t';
        return 0;
    }
    if (s[0] != '\0' && s[1] == '\0'
        && s[0] != '\n' && s[0] != '\r' && s[0] != '"') {
        *out = s[0];
        return 0;
    }
    return -1;
}

/* Returns an exit code, or -1 to carry on. */
static int parse_args(int argc, char **argv, struct cli *cli)
{
    static const struct option longopts[] = {
        { "check",     no_argument,       NULL, 'C' },
        { "delimiter", required_argument, NULL, 'd' },
        { "output",    required_argument, NULL, 'o' },
        { "color",     optional_argument, NULL, OPT_COLOR },
        { "verbose",   no_argument,       NULL, 'v' },
        { "help",      no_argument,       NULL, 'h' },
        { "version",   no_argument,       NULL, 'V' },
        { NULL, 0, NULL, 0 }
    };
    int c;

    while ((c = getopt_long(argc, argv, ":Cd:ho:vV", longopts, NULL)) != -1) {
        switch (c) {
        case 'C':
            cli->check = 1;
            break;
        case 'd':
            if (parse_delimiter(optarg, &cli->delimiter) != 0) {
                msg_error("invalid delimiter '%s': expected one character "
                          "or 'tab'", optarg);
                try_help();
                return EXIT_USAGE;
            }
            break;
        case 'o':
            cli->output = optarg;
            break;
        case OPT_COLOR:
            if (optarg == NULL) {
                cli->color = MSG_COLOR_ALWAYS;
            } else if (msg_parse_color(optarg, &cli->color) != 0) {
                msg_error("invalid --color value '%s': expected auto, "
                          "always or never", optarg);
                try_help();
                return EXIT_USAGE;
            }
            break;
        case 'v':
            cli->verbose++;
            break;
        case 'h':
            usage(stdout);
            return EXIT_CLEAN;
        case 'V':
            printf("%s %s\n", msg_progname(), csvc_version());
            return EXIT_CLEAN;
        case ':':
        case '?':
        default:
            report_bad_option(argv, c);
            try_help();
            return EXIT_USAGE;
        }
    }

    if (optind < argc)
        cli->input = argv[optind++];
    if (optind < argc) {
        msg_error("too many arguments: only one input file is supported");
        try_help();
        return EXIT_USAGE;
    }
    return -1;
}

static int on_record(const csvc_field *fields, size_t nfields, void *user)
{
    struct run_stats *st = user;

    (void)fields;
    (void)nfields;
    st->records++;
    return 0;
}

static void on_diag(const csvc_diag *d, void *user)
{
    struct run_stats *st = user;
    const char *sgr;

    switch (d->severity) {
    case CSVC_SEV_NOTE:
        st->notes++;
        if (!st->verbose)
            return;
        sgr = msg_sgr(MSG_DIM);
        break;
    case CSVC_SEV_FIXED:
        st->fixed++;
        sgr = msg_sgr(MSG_GREEN);
        break;
    case CSVC_SEV_WARNING:
        st->warnings++;
        sgr = msg_sgr(MSG_YELLOW);
        break;
    case CSVC_SEV_ERROR:
    default:
        st->errors++;
        sgr = msg_sgr(MSG_RED);
        break;
    }

    fprintf(stderr, "%s:%zu: ", st->name, d->line);
    if (d->field != 0)
        fprintf(stderr, "field %zu: ", d->field);
    fprintf(stderr, "%s%s%s%s: %s [%s]\n",
            msg_sgr(MSG_BOLD), sgr, csvc_severity_name(d->severity),
            msg_sgr(MSG_RESET), d->message, csvc_diag_name(d->code));
}

int main(int argc, char **argv)
{
    struct cli cli = { .color = MSG_COLOR_AUTO };
    struct run_stats st = { 0 };
    csvc_options opts;
    csvc_ctx *ctx;
    FILE *in;
    int rc;

    msg_init("csvclean", MSG_COLOR_AUTO);
    rc = parse_args(argc, argv, &cli);
    if (rc >= 0)
        return rc;
    msg_init("csvclean", cli.color);

    if (cli.check && cli.output != NULL)
        msg_warn("--output is ignored with --check");
    /* TODO: once the writer exists, write to a temporary file next to
     * cli.output and rename it into place, so a failed run never leaves a
     * truncated output file. */

    if (cli.input == NULL || strcmp(cli.input, "-") == 0) {
        in = stdin;
        st.name = "<stdin>";
    } else {
        in = fopen(cli.input, "rb");
        if (in == NULL) {
            msg_error("%s: %s", cli.input, strerror(errno));
            return EXIT_RUNTIME;
        }
        st.name = cli.input;
    }
    st.verbose = cli.verbose;

    csvc_options_init(&opts);
    opts.delimiter = cli.delimiter;
    opts.fixes = cli.check ? CSVC_FIX_NONE : CSVC_FIX_ALL;

    rc = csvc_new(&ctx, &opts);
    if (rc != CSVC_OK) {
        msg_error("%s", csvc_strerror(rc));
        if (in != stdin)
            fclose(in);
        return EXIT_RUNTIME;
    }
    csvc_on_record(ctx, on_record, &st);
    csvc_on_diag(ctx, on_diag, &st);

    rc = csvc_process(ctx, in);
    csvc_free(ctx);
    if (in != stdin)
        fclose(in);

    if (rc != CSVC_OK) {
        msg_error("%s: %s", st.name, csvc_strerror(rc));
        return EXIT_RUNTIME;
    }

    if (cli.verbose)
        msg_info("%zu records: %zu fixed, %zu warnings, %zu errors",
                 st.records, st.fixed, st.warnings, st.errors);

    if (cli.check)
        return (st.fixed + st.warnings + st.errors) ? EXIT_ISSUES : EXIT_CLEAN;
    return st.errors ? EXIT_ISSUES : EXIT_CLEAN;
}
