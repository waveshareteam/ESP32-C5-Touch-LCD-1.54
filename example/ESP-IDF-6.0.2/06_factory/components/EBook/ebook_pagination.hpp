#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string>

namespace ebook_paging {
// Return zero for invalid/truncated UTF-8, including embedded NUL (UTF-16 TXT).
inline size_t characterBytes(const unsigned char *s, size_t n)
{
    if (!n || !s[0]) return 0;
    if (s[0] < 0x80) return 1;
    size_t len = s[0] >= 0xc2 && s[0] <= 0xdf ? 2 :
                 s[0] >= 0xe0 && s[0] <= 0xef ? 3 :
                 s[0] >= 0xf0 && s[0] <= 0xf4 ? 4 : 0;
    if (!len || n < len) return 0;
    for (size_t i = 1; i < len; ++i) if ((s[i] & 0xc0) != 0x80) return 0;
    if ((s[0] == 0xe0 && s[1] < 0xa0) || (s[0] == 0xed && s[1] >= 0xa0) ||
        (s[0] == 0xf0 && s[1] < 0x90) || (s[0] == 0xf4 && s[1] >= 0x90)) return 0;
    return len;
}

// Fit complete UTF-8 characters, keeping byte offsets in the original file
// even though CR is removed from the displayed text.
template<class Fits>
size_t pageBytes(const char *data, size_t n, bool end_of_file, Fits fits)
{
    std::string text;
    text.reserve(n);
    size_t offset = 0;
    while (offset < n) {
        auto *p = reinterpret_cast<const unsigned char *>(data + offset);
        size_t len = characterBytes(p, n - offset);
        if (!len) {
            // A read buffer may end halfway through a valid character.
            size_t expected = p[0] >= 0xc2 && p[0] <= 0xdf ? 2 :
                              p[0] >= 0xe0 && p[0] <= 0xef ? 3 :
                              p[0] >= 0xf0 && p[0] <= 0xf4 ? 4 : 0;
            if (!end_of_file && expected > n - offset) break;
            return 0;
        }
        if (*p == '\r') { offset += len; continue; }
        text.append(data + offset, len);
        if (!fits(text.c_str())) break;
        offset += len;
    }
    return offset;
}
} // namespace ebook_paging
