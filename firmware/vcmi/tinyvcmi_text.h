// SPDX-License-Identifier: GPL-3.0-only
//
// Code-page conversion for VCMI's TextOperations::toUnicode and fromUnicode
// on the AE350, in place of Boost.Locale, which this port does not build.
// "UTF-8" passes through; the single-byte Windows pages of
// tinyvcmi_codepages.h go through their tables, skipping a byte or a
// character the page cannot hold, as Boost.Locale's default method does.
// The multi-byte pages VCMI names for Chinese, Japanese and Korean (GBK,
// CP932, CP949) are not provided: converting from them throws, as VCMI's
// own code does when its converter fails.
#pragma once

#include <cstring>
#include <stdexcept>
#include <string>

#include "tinyvcmi_codepages.h"

namespace tinyvcmi {

inline const CodePage *findCodePage(const std::string &encoding)
{
	for (const auto &page : codePages)
		if (strcasecmp(page.name, encoding.c_str()) == 0)
			return &page;
	return nullptr;
}

inline bool isUtf8Name(const std::string &encoding)
{
	return strcasecmp(encoding.c_str(), "UTF-8") == 0 || strcasecmp(encoding.c_str(), "UTF8") == 0;
}

inline void appendUtf8(std::string &out, uint32_t cp)
{
	if (cp < 0x80) {
		out += char(cp);
	} else if (cp < 0x800) {
		out += char(0xC0 | (cp >> 6));
		out += char(0x80 | (cp & 0x3F));
	} else {
		out += char(0xE0 | (cp >> 12));
		out += char(0x80 | ((cp >> 6) & 0x3F));
		out += char(0x80 | (cp & 0x3F));
	}
}

inline std::string toUtf8(const std::string &text, const std::string &encoding)
{
	if (isUtf8Name(encoding))
		return text;
	const CodePage *page = findCodePage(encoding);
	if (!page)
		throw std::runtime_error("Failed to convert text '" + text + "' from encoding " + encoding);
	std::string out;
	out.reserve(text.size() + text.size() / 4);
	for (unsigned char c : text) {
		if (c < 0x80)
			out += char(c);
		else if (uint16_t cp = page->high[c - 0x80])
			appendUtf8(out, cp);
	}
	return out;
}

inline std::string fromUtf8(const std::string &text, const std::string &encoding)
{
	if (isUtf8Name(encoding))
		return text;
	const CodePage *page = findCodePage(encoding);
	if (!page)
		throw std::runtime_error("Failed to convert text '" + text + "' to encoding " + encoding);
	std::string out;
	out.reserve(text.size());
	for (size_t i = 0; i < text.size();) {
		unsigned char c = text[i];
		size_t n = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 1;
		if (i + n > text.size())
			break;	// a truncated sequence at the end is skipped
		uint32_t cp = n == 1 ? c : c & (0xFF >> (n + 1));
		bool valid = n > 1 || c < 0x80;
		for (size_t k = 1; k < n; k++) {
			unsigned char cc = text[i + k];
			valid &= (cc & 0xC0) == 0x80;
			cp = (cp << 6) | (cc & 0x3F);
		}
		i += n;
		if (!valid)
			continue;
		if (cp < 0x80) {
			out += char(cp);
			continue;
		}
		for (int b = 0; b < 128; b++)
			if (page->high[b] == cp) {
				out += char(0x80 + b);
				break;
			}
	}
	return out;
}

} // namespace tinyvcmi
