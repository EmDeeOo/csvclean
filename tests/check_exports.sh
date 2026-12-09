#!/bin/sh
# Fail if the shared library exports a symbol without the csvc_ prefix.
set -eu

lib=$1
bad=$(nm -D --defined-only "$lib" | awk '{ print $NF }' | grep -v '^csvc_' || true)

if [ -n "$bad" ]; then
    echo "symbols exported without the csvc_ prefix:" >&2
    echo "$bad" >&2
    exit 1
fi
