#!/bin/sh
# Shared by project setup and the Premake bootstrap. A cached archive is
# reusable across workspaces only if its checksum matches the pinned version.

cache="$HOME/Library/Caches/premake"
mkdir -p "$cache"

matches_digest() {
    [ -f "$1" ] || return 1

    actual=$(shasum -a 256 < "$1" | cut -d " " -f 1)
    [ "$actual" = "$2" ]
}

download() (
    url=$1
    archive=$2
    digest=$3

    if matches_digest "$archive" "$digest"; then
        exit 0
    fi

    temp=$(mktemp "$cache/download.XXXXXX")
    trap 'rm -f "$temp"' EXIT

    echo "Downloading ${archive##*/}..."
    curl -fsSL --retry 2 --connect-timeout 15 --max-time 180 "$url" -o "$temp"

    if ! matches_digest "$temp" "$digest"; then
        echo "Unexpected checksum for ${archive##*/}" >&2
        exit 1
    fi

    mv "$temp" "$archive"
)
