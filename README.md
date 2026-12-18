# csvclean

A streaming CSV checker and repairer written in C:

- **libcsvclean**: the library (`libcsvclean.a`, `libcsvclean.so`, `csvclean.h`, `csvclean.pc`)
- **csvclean**: a command line tool built on the library

## Status

In progress.

- Done: the public API, command-line option handling, and a streaming tokenizer
  that recovers from stray and unclosed quotes. The tokenizer has 26 test cases.
- Next: the record layer, then connecting it to `csvc_process()`. Until then,
  processing a file returns "not implemented yet".

## Build

```sh
meson setup build
meson compile -C build
meson test -C build
```

With sanitizers:

```sh
meson setup build-asan -Db_sanitize=address,undefined
meson test -C build-asan
```

## Planned usage

```sh
csvclean --check data.csv           # report problems; exit 1 if any
csvclean -o clean.csv data.csv      # repair
csvclean --help
```

## Layout

```
include/csvclean.h   public API
src/lib/             library
src/cli/             command line tool
tests/               unit tests and sample files
```

## License

MIT, see [LICENSE](LICENSE).
