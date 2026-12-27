#include "text.h"

#include <atomic>
#include <filesystem>
#include <fstream>

namespace nexas {

#include "sjis_table.inc"
#include "gbk_table.inc"

namespace {

std::atomic<int> g_text_encoding{static_cast<int>(TextEncoding::ShiftJis)};

std::string lower_ascii_str(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

std::filesystem::path to_u8_path(const std::string& s) {
#if defined(__cpp_char8_t)
    return std::filesystem::path(std::u8string(s.begin(), s.end()));
#else
    return std::filesystem::u8path(s);
#endif
}

std::string from_u8_path(const std::filesystem::path& p) {
#if defined(__cpp_char8_t)
    auto s = p.u8string();
    return std::string(s.begin(), s.end());
#else
    return p.u8string();
#endif
}

bool is_gbk_patched_aozora_exe(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    uint8_t header[0x200] = {};
    in.read(reinterpret_cast<char*>(header), sizeof(header));
    if (in.gcount() < 0x100 || header[0] != 'M' || header[1] != 'Z') return false;
    uint32_t pe = header[0x3c] | (header[0x3d] << 8) | (header[0x3e] << 16) | (static_cast<uint32_t>(header[0x3f]) << 24);
    if (pe + 12 > sizeof(header)) return false;
    uint32_t sig = header[pe] | (header[pe + 1] << 8) | (header[pe + 2] << 16) | (static_cast<uint32_t>(header[pe + 3]) << 24);
    if (sig != 0x4550u) return false;
    uint32_t ts = header[pe + 8] | (header[pe + 9] << 8) | (header[pe + 10] << 16) | (static_cast<uint32_t>(header[pe + 11]) << 24);
    if (ts != 0x449f429au) return false; // Aozora.exe (2006)
    in.seekg(0x3a39, std::ios::beg);
    char charset = 0;
    return in.read(&charset, 1) && static_cast<uint8_t>(charset) == 0x86u; // GB2312_CHARSET
}

} // namespace

void set_text_encoding(TextEncoding encoding) {
    g_text_encoding.store(static_cast<int>(encoding), std::memory_order_relaxed);
}

TextEncoding text_encoding() {
    return static_cast<TextEncoding>(g_text_encoding.load(std::memory_order_relaxed));
}

bool detect_gbk_game(const std::string& game_dir) {
    if (game_dir.empty()) return false;
    std::error_code ec;
    const auto dir = to_u8_path(game_dir);
    if (!std::filesystem::is_directory(dir, ec)) return false;
    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (!entry.is_regular_file(ec)) continue;
        std::string fname = lower_ascii_str(from_u8_path(entry.path().filename()));
        if (fname == "encoding.gbk" || fname == "gbk.txt") return true;
        std::string ext = lower_ascii_str(from_u8_path(entry.path().extension()));
        std::string stem = lower_ascii_str(from_u8_path(entry.path().stem()));
        if (ext == ".pac" && (stem == "ck-gal" || (stem.size() > 6 && stem.rfind("ck-gal", 0) == 0)))
            return true;
        if (ext == ".exe" && is_gbk_patched_aozora_exe(entry.path()))
            return true;
    }
    return false;
}

void append_utf8(std::string& out, char32_t c) {
    if (c < 0x80) {
        out += static_cast<char>(c);
    } else if (c < 0x800) {
        out += static_cast<char>(0xC0 | (c >> 6));
        out += static_cast<char>(0x80 | (c & 0x3F));
    } else if (c < 0x10000) {
        out += static_cast<char>(0xE0 | (c >> 12));
        out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (c & 0x3F));
    } else {
        out += static_cast<char>(0xF0 | (c >> 18));
        out += static_cast<char>(0x80 | ((c >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (c & 0x3F));
    }
}

static int lead_index(uint8_t b) {
    if (b >= 0x81 && b <= 0x9F) return b - 0x81;
    if (b >= 0xE0 && b <= 0xFC) return b - 0xE0 + 31;
    return -1;
}

std::string sjis_to_utf8_strict(std::string_view sjis) {
    std::string out;
    out.reserve(sjis.size() * 3 / 2);
    for (size_t i = 0; i < sjis.size(); ++i) {
        uint8_t b = static_cast<uint8_t>(sjis[i]);
        if (b < 0x80) {
            out += static_cast<char>(b);
            continue;
        }
        if (b >= 0xA1 && b <= 0xDF) { // half-width katakana
            append_utf8(out, 0xFF61 + (b - 0xA1));
            continue;
        }
        int lead = lead_index(b);
        if (lead >= 0 && i + 1 < sjis.size()) {
            uint8_t t = static_cast<uint8_t>(sjis[i + 1]);
            if (t >= 0x40 && t <= 0xFC) {
                uint16_t c = kSjisTable[lead][t - 0x40];
                append_utf8(out, c ? c : 0xFFFD);
                ++i;
                continue;
            }
        }
        append_utf8(out, 0xFFFD);
    }
    return out;
}

std::string gbk_to_utf8(std::string_view gbk) {
    std::string out;
    out.reserve(gbk.size() * 3 / 2);
    for (size_t i = 0; i < gbk.size(); ++i) {
        uint8_t b = static_cast<uint8_t>(gbk[i]);
        if (b < 0x80) {
            out += static_cast<char>(b);
            continue;
        }
        if (b == 0x80) {
            append_utf8(out, 0x20AC); // Euro sign in CP936
            continue;
        }
        if (b >= 0x81 && b <= 0xFE && i + 1 < gbk.size()) {
            uint8_t t = static_cast<uint8_t>(gbk[i + 1]);
            if (t >= 0x40 && t <= 0xFE && t != 0x7F) {
                uint16_t c = kGbkTable[b - 0x81][t - 0x40];
                append_utf8(out, c ? c : 0xFFFD);
                ++i;
                continue;
            }
        }
        append_utf8(out, 0xFFFD);
    }
    return out;
}

std::string sjis_to_utf8(std::string_view sjis) {
    if (text_encoding() == TextEncoding::Gbk) return gbk_to_utf8(sjis);
    return sjis_to_utf8_strict(sjis);
}

std::u32string utf8_to_utf32(std::string_view s) {
    std::u32string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size();) {
        uint8_t b = static_cast<uint8_t>(s[i]);
        char32_t c;
        int extra;
        if (b < 0x80) { c = b; extra = 0; }
        else if ((b & 0xE0) == 0xC0) { c = b & 0x1F; extra = 1; }
        else if ((b & 0xF0) == 0xE0) { c = b & 0x0F; extra = 2; }
        else if ((b & 0xF8) == 0xF0) { c = b & 0x07; extra = 3; }
        else { out += U'�'; ++i; continue; }
        if (i + extra >= s.size()) { // truncated sequence at the end
            out += U'�';
            break;
        }
        for (int k = 1; k <= extra; ++k) c = (c << 6) | (static_cast<uint8_t>(s[i + k]) & 0x3F);
        out += c;
        i += extra + 1;
    }
    return out;
}

std::string utf32_to_utf8(std::u32string_view text) {
    std::string out;
    out.reserve(text.size() * 3);
    for (char32_t c : text) append_utf8(out, c);
    return out;
}

} // namespace nexas
