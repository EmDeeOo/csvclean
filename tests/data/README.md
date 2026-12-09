# Test samples

One small, nasty file per problem. For a sample called `NAME`:

- `NAME.csv`: the input
- `NAME.expected.csv`: the output of `csvclean` (fix mode)
- `NAME.expected.diag`: the diagnostics, one per line, as `csvclean` prints them

Keep each sample focused on a single fault, so a failing test points at one
place in the code.
