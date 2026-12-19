/*
 * pdftext - dump the text of a PDF file, page by page.
 *
 * Copyright (C) 2026 pdftext authors
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see
 * <https://www.gnu.org/licenses/old-licenses/gpl-2.0.html>.
 */

/*
 * Usage:
 *   pdftext <input> <output>
 *
 * Either argument may be "-", which selects the standard stream instead of
 * a file: "-" as input reads the PDF from standard input, and "-" as output
 * writes the text to standard output.  Typical invocations:
 *
 *   pdftext in.pdf out.txt     file  -> file
 *   pdftext - -                stdin -> stdout (binary-safe pipe)
 *   pdftext in.pdf -           file  -> stdout
 *   pdftext - out.txt          stdin -> file
 *
 * The output is UTF-8 without a BOM.  The text of each page is written in
 * page order, and a single form-feed character ('\f') separates one page
 * from the next.  There is no separator after the last page.  Form-feed
 * characters that occur inside a page's text are dropped, so '\f' always
 * unambiguously marks a page boundary.  A page whose text cannot be
 * extracted contributes an empty stretch between its surrounding separators.
 *
 * Exit codes:
 *   0   success (output written, possibly empty)
 *   1   bad command line, or the input could not be read
 *   2   the input is not a readable PDF (damaged or password-locked)
 *   3   the output could not be written
 */

#include <poppler/cpp/poppler-document.h>
#include <poppler/cpp/poppler-page.h>

#include <cstdio>
#include <cstring>
#include <cwchar>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#endif

namespace {

/* Read all bytes from a binary input stream. */
std::string slurp_stream(std::istream &in)
{
    std::ostringstream buf;
    buf << in.rdbuf();
    return buf.str();
}

/* Read all bytes from a file.  Returns an empty string when the file cannot
 * be opened (or is itself empty). */
std::string slurp_file(const std::filesystem::path &path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return {};
    }
    return slurp_stream(in);
}

bool spit_stream(std::ostream &out, const std::string &bytes)
{
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    return out.good();
}

bool spit_file(const std::filesystem::path &path, const std::string &bytes)
{
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) {
        return false;
    }
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    return out.good();
}

/* Form feeds never appear in the returned text: they are reserved for
 * the page separator. */
std::string page_text_without_form_feeds(const poppler::page *page)
{
    std::string text = page->text().to_utf8().data();
    std::string::size_type pos = 0;
    while ((pos = text.find('\f', pos)) != std::string::npos) {
        text.erase(pos, 1);
    }
    return text;
}

/* Load a PDF from raw bytes and dump per-page text.  Returns false when the
 * bytes are not a readable PDF (damaged or password-locked). */
bool extract_text(const std::string &pdf, std::string &out_text)
{
    poppler::document *doc = poppler::document::load_from_raw_data(
        pdf.data(), static_cast<int>(pdf.size()));
    if (doc == nullptr || doc->is_locked()) {
        delete doc;
        return false;
    }

    std::string bytes;
    const int pages = doc->pages();
    for (int i = 0; i < pages; ++i) {
        poppler::page *page = doc->create_page(i);
        if (page != nullptr) {
            try {
                bytes += page_text_without_form_feeds(page);
            } catch (...) {
                /* leave this page's slot empty, keep going */
            }
            delete page;
        }
        if (i + 1 < pages) {
            bytes += '\f';
        }
    }
    delete doc;

    out_text = bytes;
    return true;
}

int run(const std::filesystem::path &input, const std::filesystem::path &output,
        bool input_is_stdin, bool output_is_stdout)
{
    std::string pdf;
    if (input_is_stdin) {
        pdf = slurp_stream(std::cin);
    } else {
        pdf = slurp_file(input);
    }
    if (pdf.empty()) {
        std::fprintf(stderr, "pdftext: cannot read input\n");
        return 1;
    }

    std::string text;
    if (!extract_text(pdf, text)) {
        std::fprintf(stderr,
                     "pdftext: not a readable PDF (damaged or locked)\n");
        return 2;
    }

    const bool ok = output_is_stdout ? spit_stream(std::cout, text)
                                     : spit_file(output, text);
    if (!ok) {
        std::fprintf(stderr, "pdftext: cannot write output\n");
        return 3;
    }
    return 0;
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t **argv)
{
    /* A PDF is arbitrary bytes: stdin and stdout must be binary so no line
     * ending is translated and 0x1A is not mistaken for end-of-file. */
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);

    if (argc != 3) {
        std::fprintf(stderr, "usage: pdftext <input|-> <output|->\n");
        return 1;
    }

    const bool input_is_stdin = std::wcscmp(argv[1], L"-") == 0;
    const bool output_is_stdout = std::wcscmp(argv[2], L"-") == 0;
    return run(std::filesystem::path(argv[1]), std::filesystem::path(argv[2]),
               input_is_stdin, output_is_stdout);
}
#else
int main(int argc, char **argv)
{
    if (argc != 3) {
        std::fprintf(stderr, "usage: pdftext <input|-> <output|->\n");
        return 1;
    }

    const bool input_is_stdin = std::strcmp(argv[1], "-") == 0;
    const bool output_is_stdout = std::strcmp(argv[2], "-") == 0;
    return run(std::filesystem::path(argv[1]), std::filesystem::path(argv[2]),
               input_is_stdin, output_is_stdout);
}
#endif
