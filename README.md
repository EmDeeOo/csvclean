# csvclean

A streaming CSV checker and repairer written in C:

- **libcsvclean**: the library (`libcsvclean.a`, `libcsvclean.so`, `csvclean.h`, `csvclean.pc`)
- **csvclean**: a command line tool built on the library

Status: skeleton only. The API and the CLI exist, but processing returns "not
implemented yet". The design is in `notes/csvclean-handoff.md`.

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

## Usage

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
