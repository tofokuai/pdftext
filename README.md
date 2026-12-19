# pdftext

Dump the text of a PDF file, page by page, to a plain UTF-8 text file.

    pdftext <input> <output>

Either argument may be `-`, which selects the standard stream instead of
a file: `-` as input reads the PDF from standard input, and `-` as
output writes the text to standard output. Both are binary-safe on
Windows.

    pdftext in.pdf out.txt     file  -> file
    pdftext - -                stdin -> stdout
    pdftext in.pdf -           file  -> stdout
    pdftext - out.txt          stdin -> file

Pages come out in order, separated by a single form-feed character
(`\f`). There is no separator after the last page. Form feeds inside a
page's own text are dropped, so splitting the output on `\f` gives you
exactly one chunk per page — empty chunks mean the page had no
extractable text.

Exit codes:

| code | meaning                                              |
|------|------------------------------------------------------|
| 0    | success (output written, possibly empty)             |
| 1    | bad command line, or input could not be read         |
| 2    | not a readable PDF (damaged or password-locked)      |
| 3    | output could not be written                          |

Intended for batch pipelines and text indexing systems that want
poppler-quality extraction behind a dead-simple command line.

## Building (Windows, static)

Requires [vcpkg](https://vcpkg.io) and CMake 3.20+ with an MSVC toolset.

    cmake -S . -B build -A x64 \
      -DCMAKE_TOOLCHAIN_FILE=<vcpkg-root>/scripts/buildsystems/vcpkg.cmake \
      -DVCPKG_TARGET_TRIPLET=x64-windows-static
    cmake --build build --config Release

The result is a single self-contained `build/Release/pdftext.exe`.

## Building (Linux/macOS)

    cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=<vcpkg-root>/scripts/buildsystems/vcpkg.cmake
    cmake --build build

## License

Copyright (C) 2026 pdftext authors.

This program is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the
Free Software Foundation; either version 2 of the License, or (at your
option) any later version. See [LICENSE](LICENSE) for the full text.

It depends on [poppler](https://poppler.freedesktop.org/), which is
licensed under the GPL-2.0-or-later; the resulting binary is therefore
covered by the same terms.
