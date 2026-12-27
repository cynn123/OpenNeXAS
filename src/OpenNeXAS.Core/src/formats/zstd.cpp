// Zstandard decompression (RFC 8878), for the .pac archives of compression 6 and 7: the games from
// about 2018 on. Frames without a dictionary; the content checksum is skipped, not compared.
#include "compression.h"

#include <algorithm>
#include <cstring>

namespace nexas {
namespace {

struct BadData {};

void require(bool ok) {
    if (!ok) throw BadData{};
}

int high_bit(uint32_t v) {
    int n = -1;
    while (v) { v >>= 1; ++n; }
    return n;
}

uint32_t read_le(const uint8_t* p, size_t n) {
    uint32_t v = 0;
    for (size_t i = 0; i < n; ++i) v |= static_cast<uint32_t>(p[i]) << (8 * i);
    return v;
}

// Bits first to last, the lowest bit of a byte first (the FSE table descriptions).
class ForwardBits {
public:
    ForwardBits(const uint8_t* data, size_t size) : data_(data), size_(size) {}
    uint32_t read(int count) {
        uint32_t v = 0;
        for (int i = 0; i < count; ++i, ++pos_)
            if ((pos_ >> 3) < size_) v |= static_cast<uint32_t>((data_[pos_ >> 3] >> (pos_ & 7)) & 1) << i;
        return v;
    }
    void unread(int count) { pos_ -= count; }
    size_t bytes_used() const {
        size_t n = (pos_ + 7) >> 3;
        require(n <= size_);
        return n;
    }

private:
    const uint8_t* data_;
    size_t size_;
    size_t pos_ = 0;
};

// Bits last to first: the stream ends with a 1 bit that is not part of it. Reading on past the
// start gives zeros and makes left() negative.
class BackwardBits {
public:
    BackwardBits(const uint8_t* data, size_t size) : data_(data), size_(size) {
        require(size > 0 && data[size - 1] != 0);
        left_ = static_cast<int64_t>(size - 1) * 8 + high_bit(data[size - 1]);
    }
    uint32_t peek(int count) const { return at(left_ - count, count); }
    void skip(int count) { left_ -= count; }
    uint32_t read(int count) {
        uint32_t v = peek(count);
        skip(count);
        return v;
    }
    int64_t left() const { return left_; }

private:
    uint32_t at(int64_t from, int count) const {
        if (count == 0) return 0;
        if (from < 0) {
            if (from + count <= 0) return 0;
            return at(0, static_cast<int>(from + count)) << -from;
        }
        size_t byte = static_cast<size_t>(from >> 3);
        uint64_t v = 0;
        if (byte + 8 <= size_) {
            std::memcpy(&v, data_ + byte, 8);  // little-endian on every target
        } else {
            for (size_t i = 0; byte + i < size_; ++i) v |= static_cast<uint64_t>(data_[byte + i]) << (8 * i);
        }
        return static_cast<uint32_t>((v >> (from & 7)) & ((uint64_t{1} << count) - 1));
    }

    const uint8_t* data_;
    size_t size_;
    int64_t left_ = 0;
};

struct FseTable {
    struct Cell {
        uint8_t symbol = 0;
        uint8_t bits = 0;
        uint16_t base = 0;
    };
    std::vector<Cell> cells;
    int log = 0;

    void build(const std::vector<int>& counts, int table_log) {
        log = table_log;
        const uint32_t size = 1u << log;
        cells.assign(size, Cell{});
        std::vector<uint32_t> next(counts.size());
        uint32_t high = size;  // the symbols of "less than 1" fill the table from its end
        for (size_t s = 0; s < counts.size(); ++s) {
            if (counts[s] == -1) {
                require(high > 0);
                cells[--high].symbol = static_cast<uint8_t>(s);
                next[s] = 1;
            } else {
                next[s] = static_cast<uint32_t>(counts[s]);
            }
        }
        const uint32_t step = (size >> 1) + (size >> 3) + 3, mask = size - 1;
        uint32_t pos = 0;
        for (size_t s = 0; s < counts.size(); ++s) {
            for (int i = 0; i < counts[s]; ++i) {
                cells[pos].symbol = static_cast<uint8_t>(s);
                do pos = (pos + step) & mask;
                while (pos >= high && high > 0);
            }
        }
        require(pos == 0);
        for (Cell& c : cells) {
            uint32_t x = next[c.symbol]++;
            require(x > 0);
            c.bits = static_cast<uint8_t>(log - high_bit(x));
            c.base = static_cast<uint16_t>((x << c.bits) - size);
        }
    }

    void set_single(uint8_t symbol) {
        log = 0;
        cells.assign(1, Cell{});
        cells[0].symbol = symbol;
    }

    // A table description; returns its size in bytes.
    size_t read(const uint8_t* src, size_t size, int max_log, size_t max_symbols) {
        ForwardBits in(src, size);
        const int table_log = static_cast<int>(in.read(4)) + 5;
        require(table_log <= max_log);
        int remaining = 1 << table_log;
        std::vector<int> counts;
        while (remaining > 0) {
            require(counts.size() < max_symbols);
            const int bits = high_bit(static_cast<uint32_t>(remaining + 1)) + 1;
            int v = static_cast<int>(in.read(bits));
            const int low = (1 << (bits - 1)) - 1;
            const int threshold = (1 << bits) - 1 - (remaining + 1);
            if ((v & low) < threshold) {
                in.unread(1);
                v &= low;
            } else if (v > low) {
                v -= threshold;
            }
            const int count = v - 1;
            remaining -= count < 0 ? -count : count;
            counts.push_back(count);
            if (count == 0) {
                uint32_t repeat;
                do {
                    repeat = in.read(2);
                    counts.insert(counts.end(), repeat, 0);
                    require(counts.size() <= max_symbols);
                } while (repeat == 3);
            }
        }
        require(remaining == 0);
        const size_t used = in.bytes_used();
        build(counts, table_log);
        return used;
    }
};

struct FseState {
    const FseTable* table = nullptr;
    uint32_t state = 0;

    void start(const FseTable& t, BackwardBits& in) {
        table = &t;
        state = in.read(t.log);
    }
    uint8_t symbol() const { return table->cells[state].symbol; }
    void advance(BackwardBits& in) {
        const FseTable::Cell& c = table->cells[state];
        state = c.base + in.read(c.bits);
    }
};

struct HuffmanTable {
    struct Cell {
        uint8_t symbol = 0;
        uint8_t bits = 0;
    };
    std::vector<Cell> cells;
    int log = 0;

    // A tree description; returns its size in bytes.
    size_t read(const uint8_t* src, size_t size) {
        require(size > 0);
        const size_t head = src[0];
        std::vector<uint8_t> weights;
        size_t used;
        if (head >= 128) {
            const size_t count = head - 127;
            used = 1 + (count + 1) / 2;
            require(used <= size);
            for (size_t i = 0; i < count; ++i) {
                const uint8_t b = src[1 + i / 2];
                weights.push_back(i % 2 == 0 ? b >> 4 : b & 15);
            }
        } else {
            used = 1 + head;
            require(used <= size);
            FseTable table;
            const size_t n = table.read(src + 1, head, 6, 256);
            BackwardBits in(src + 1 + n, head - n);
            FseState a, b;
            a.start(table, in);
            b.start(table, in);
            for (;;) {  // the two states take turns; the stream's end is where it runs out
                require(weights.size() < 255);
                weights.push_back(a.symbol());
                a.advance(in);
                if (in.left() < 0) {
                    weights.push_back(b.symbol());
                    break;
                }
                std::swap(a, b);
            }
        }
        // The last symbol's weight is not stored: it fills the sum up to a power of two.
        uint32_t sum = 0;
        for (uint8_t w : weights) {
            require(w <= 11);
            if (w) sum += 1u << (w - 1);
        }
        require(sum > 0 && weights.size() < 256);
        log = high_bit(sum) + 1;
        require(log <= 11);
        const uint32_t rest = (1u << log) - sum;
        require((rest & (rest - 1)) == 0);
        weights.push_back(static_cast<uint8_t>(high_bit(rest) + 1));

        cells.assign(size_t{1} << log, Cell{});
        size_t pos = 0;
        for (int w = 1; w <= log; ++w) {
            for (size_t s = 0; s < weights.size(); ++s) {
                if (weights[s] != w) continue;
                const size_t span = size_t{1} << (w - 1);
                require(pos + span <= cells.size());
                for (size_t i = 0; i < span; ++i) {
                    cells[pos + i].symbol = static_cast<uint8_t>(s);
                    cells[pos + i].bits = static_cast<uint8_t>(log + 1 - w);
                }
                pos += span;
            }
        }
        require(pos == cells.size());
        return used;
    }

    void decode(const uint8_t* src, size_t size, uint8_t* dst, size_t count) const {
        BackwardBits in(src, size);
        for (size_t i = 0; i < count; ++i) {
            const Cell& c = cells[in.peek(log)];
            dst[i] = c.symbol;
            in.skip(c.bits);
        }
        require(in.left() == 0);
    }
};

struct Extra {
    uint32_t base;
    uint8_t bits;
};

Extra literal_length(uint8_t code) {
    static const Extra table[] = {{16, 1}, {18, 1}, {20, 1}, {22, 1}, {24, 2}, {28, 2}, {32, 3}, {40, 3}, {48, 4}, {64, 6},
                                  {128, 7}, {256, 8}, {512, 9}, {1024, 10}, {2048, 11}, {4096, 12}, {8192, 13},
                                  {16384, 14}, {32768, 15}, {65536, 16}};
    require(code <= 35);
    return code < 16 ? Extra{code, 0} : table[code - 16];
}

Extra match_length(uint8_t code) {
    static const Extra table[] = {{35, 1}, {37, 1}, {39, 1}, {41, 1}, {43, 2}, {47, 2}, {51, 3}, {59, 3}, {67, 4}, {83, 4},
                                  {99, 5}, {131, 7}, {259, 8}, {515, 9}, {1027, 10}, {2051, 11}, {4099, 12},
                                  {8195, 13}, {16387, 14}, {32771, 15}, {65539, 16}};
    require(code <= 52);
    return code < 32 ? Extra{code + 3u, 0} : table[code - 32];
}

// What one frame's blocks hand on to the next: the tables and the last three offsets.
class Frame {
public:
    explicit Frame(std::vector<uint8_t>& out, size_t limit) : out_(out), start_(out.size()), limit_(limit) {}

    void compressed_block(const uint8_t* src, size_t size) {
        const size_t used = literals(src, size);
        sequences(src + used, size - used);
    }

private:
    size_t literals(const uint8_t* src, size_t size) {
        require(size > 0);
        const int type = src[0] & 3, format = (src[0] >> 2) & 3;
        if (type < 2) {  // as they are, or one byte repeated
            const size_t head = format == 1 ? 2 : format == 3 ? 3 : 1;
            require(size >= head);
            const size_t count = read_le(src, head) >> (head == 1 ? 3 : 4);
            const size_t stored = type == 0 ? count : 1;
            require(size >= head + stored && count <= kMaxBlock);
            if (type == 0) literals_.assign(src + head, src + head + count);
            else literals_.assign(count, src[head]);
            return head + stored;
        }
        const size_t head = format < 2 ? 3 : format == 2 ? 4 : 5;
        const int width = format < 2 ? 10 : format == 2 ? 14 : 18;
        require(size >= head);
        uint64_t v = 0;
        for (size_t i = 0; i < head; ++i) v |= static_cast<uint64_t>(src[i]) << (8 * i);
        const size_t count = static_cast<size_t>((v >> 4) & ((1u << width) - 1));
        const size_t packed = static_cast<size_t>((v >> (4 + width)) & ((1u << width) - 1));
        require(size >= head + packed && count <= kMaxBlock);
        const uint8_t* p = src + head;
        size_t left = packed;
        if (type == 2) {
            const size_t n = huffman_.read(p, left);
            p += n;
            left -= n;
        } else {
            require(!huffman_.cells.empty());
        }
        literals_.resize(count);
        if (format == 0) {
            huffman_.decode(p, left, literals_.data(), count);
        } else {
            require(left >= 6);
            const size_t part = (count + 3) / 4;
            require(part * 3 <= count);
            size_t sizes[4] = {read_le(p, 2), read_le(p + 2, 2), read_le(p + 4, 2), 0};
            require(sizes[0] + sizes[1] + sizes[2] + 6 <= left);
            sizes[3] = left - 6 - sizes[0] - sizes[1] - sizes[2];
            p += 6;
            for (size_t i = 0; i < 4; ++i) {
                huffman_.decode(p, sizes[i], literals_.data() + part * i, i < 3 ? part : count - part * 3);
                p += sizes[i];
            }
        }
        return head + packed;
    }

    // One of the three symbol tables, as the block's mode says; returns the bytes it took.
    static size_t symbol_table(FseTable& table, int mode, const uint8_t* src, size_t size, const std::vector<int>& standard,
                               int standard_log, int max_log, size_t max_symbols) {
        switch (mode) {
            case 0: table.build(standard, standard_log); return 0;
            case 1:
                require(size > 0);
                table.set_single(src[0]);
                return 1;
            case 2: return table.read(src, size, max_log, max_symbols);
            default: require(!table.cells.empty()); return 0;
        }
    }

    void sequences(const uint8_t* src, size_t size) {
        static const std::vector<int> kLiteral = {4, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 2, 2,
                                                  2, 2, 2, 2, 2, 2, 2, 3, 2, 1, 1, 1, 1, 1, -1, -1, -1, -1};
        static const std::vector<int> kMatch = {1, 4, 3, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1,
                                                1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
                                                1, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, -1, -1, -1, -1, -1, -1};
        static const std::vector<int> kOffset = {1, 1, 1, 1, 1, 1, 2, 2, 2, 1, 1, 1, 1, 1, 1,
                                                 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, -1, -1, -1, -1};
        require(size > 0);
        size_t pos = 1, count = src[0];
        if (count >= 128) {
            if (count < 255) {
                require(size >= 2);
                count = ((count - 128) << 8) + src[1];
                pos = 2;
            } else {
                require(size >= 3);
                count = read_le(src + 1, 2) + 0x7F00;
                pos = 3;
            }
        }
        size_t literal = 0;
        if (count > 0) {
            require(pos < size);
            const int modes = src[pos++];
            require((modes & 3) == 0);
            pos += symbol_table(literal_table_, modes >> 6, src + pos, size - pos, kLiteral, 6, 9, 36);
            pos += symbol_table(offset_table_, (modes >> 4) & 3, src + pos, size - pos, kOffset, 5, 8, 32);
            pos += symbol_table(match_table_, (modes >> 2) & 3, src + pos, size - pos, kMatch, 6, 9, 53);
            BackwardBits in(src + pos, size - pos);
            FseState ll, of, ml;
            ll.start(literal_table_, in);
            of.start(offset_table_, in);
            ml.start(match_table_, in);
            for (size_t i = 0; i < count; ++i) {
                const uint8_t code = of.symbol();
                require(code <= 31);
                const uint32_t value = (1u << code) + in.read(code);
                const Extra m = match_length(ml.symbol());
                const size_t match = m.base + in.read(m.bits);
                const Extra l = literal_length(ll.symbol());
                const size_t run = l.base + in.read(l.bits);
                if (i + 1 < count) {
                    ll.advance(in);
                    ml.advance(in);
                    of.advance(in);
                }
                require(in.left() >= 0 && run <= literals_.size() - literal);
                put(literals_.data() + literal, run);
                literal += run;
                copy(offset(value, run == 0), match);
            }
            require(in.left() == 0);
        }
        put(literals_.data() + literal, literals_.size() - literal);
    }

    size_t offset(uint32_t value, bool no_literals) {
        size_t result;
        if (value > 3) {
            result = value - 3;
            last_[2] = last_[1];
            last_[1] = last_[0];
        } else {
            const uint32_t index = value - 1 + (no_literals ? 1 : 0);
            if (index == 0) return last_[0];
            result = index < 3 ? last_[index] : last_[0] - 1;
            if (index > 1) last_[2] = last_[1];
            last_[1] = last_[0];
        }
        last_[0] = result;
        return result;
    }

    void put(const uint8_t* p, size_t n) {
        require(n <= limit_ - out_.size());
        out_.insert(out_.end(), p, p + n);
    }

    void copy(size_t distance, size_t n) {
        require(distance > 0 && distance <= out_.size() - start_ && n <= limit_ - out_.size());
        const size_t at = out_.size();
        out_.resize(at + n);
        uint8_t* d = out_.data() + at;
        const uint8_t* s = d - distance;
        if (distance >= n) std::memcpy(d, s, n);
        else for (size_t i = 0; i < n; ++i) d[i] = s[i];  // the copy runs into what it has just written
    }

public:
    static constexpr size_t kMaxBlock = 128 * 1024;

private:
    std::vector<uint8_t>& out_;
    size_t start_;
    size_t limit_;
    std::vector<uint8_t> literals_;
    HuffmanTable huffman_;
    FseTable literal_table_, offset_table_, match_table_;
    size_t last_[3] = {1, 4, 8};
};

// One frame; returns its size in bytes.
size_t read_frame(const uint8_t* src, size_t size, std::vector<uint8_t>& out, size_t limit) {
    require(size >= 5);
    const uint32_t magic = read_le(src, 4);
    if ((magic & 0xFFFFFFF0u) == 0x184D2A50u) {  // a frame to skip
        require(size >= 8);
        const uint64_t end = 8 + static_cast<uint64_t>(read_le(src + 4, 4));
        require(end <= size);
        return static_cast<size_t>(end);
    }
    require(magic == 0xFD2FB528u);
    const int flags = src[4];
    require((flags & 8) == 0);
    const bool single = (flags & 0x20) != 0, checksum = (flags & 4) != 0;
    static const size_t kDictionary[] = {0, 1, 2, 4}, kContent[] = {0, 2, 4, 8};
    size_t pos = 5 + (single ? 0 : 1) + kDictionary[flags & 3] + kContent[flags >> 6];
    if (single && (flags >> 6) == 0) ++pos;

    Frame frame(out, limit);
    for (bool last = false; !last;) {
        require(pos <= size && size - pos >= 3);
        const uint32_t head = read_le(src + pos, 3);
        pos += 3;
        last = (head & 1) != 0;
        const int type = (head >> 1) & 3;
        const size_t length = head >> 3, stored = type == 1 ? 1 : length;
        require(type != 3 && stored <= size - pos);
        if (type == 2) {
            frame.compressed_block(src + pos, length);
        } else {
            require(length <= limit - out.size());
            if (type == 0) out.insert(out.end(), src + pos, src + pos + length);
            else out.insert(out.end(), length, src[pos]);
        }
        pos += stored;
    }
    if (checksum) pos += 4;
    require(pos <= size);
    return pos;
}

}  // namespace

std::vector<uint8_t> zstd_decompress(const uint8_t* src, size_t src_size, size_t dst_size) {
    std::vector<uint8_t> out;
    out.reserve(dst_size);
    try {
        for (size_t pos = 0; pos < src_size && out.size() < dst_size;) pos += read_frame(src + pos, src_size - pos, out, dst_size);
    } catch (const BadData&) {
        // what was read so far: the caller sees that it is too short
    }
    return out;
}

}  // namespace nexas
