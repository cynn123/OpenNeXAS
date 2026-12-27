#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace nexas {

enum class TextEncoding {
    ShiftJis,
    Gbk,
};

// Active legacy encoding used by sjis_to_utf8() for the currently opened/inspected game folder.
void set_text_encoding(TextEncoding encoding);
TextEncoding text_encoding();

// Detect whether a game directory uses a GBK (CP936) Simplified Chinese patch
// (e.g., CK-GAL*.pac archives, an encoding.gbk marker, or a GB2312_CHARSET-patched Aozora exe).
bool detect_gbk_game(const std::string& game_dir);

// Shift-JIS (CP932) or GBK (CP936, when TextEncoding::Gbk is active) → UTF-8. Unmapped bytes become U+FFFD.
std::string sjis_to_utf8(std::string_view sjis);
std::string sjis_to_utf8_strict(std::string_view sjis);
std::string gbk_to_utf8(std::string_view gbk);

// UTF-8 ↔ UTF-32 (the engine keeps message text as code points so that per-character
// data lines up with the UI's characters; game text is all in the BMP).
std::u32string utf8_to_utf32(std::string_view utf8);
std::string utf32_to_utf8(std::u32string_view text);
void append_utf8(std::string& out, char32_t c);

} // namespace nexas
