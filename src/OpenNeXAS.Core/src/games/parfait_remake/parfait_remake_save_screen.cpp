// Parfait Remake's save / load screen (CSaveMenuManager 0x605720, its items CSaveMenu 0x6040f0 / 0x602e70) and the same
// saves in the save panel in play. docs/engine-notes.md, "Parfait Remake".
#include "game.h"
#include "parfait_remake.h"
#include "text.h"
#include "ui/ui_shared.h"

#include <algorithm>
#include <cmath>
#include <filesystem>

namespace nexas {

using namespace screen_ui;

namespace {

// Kept between openings: the page of the list, and the panel's first save.
int g_page = 0, g_panel_first = 0;

class SaveScreen : public HitScreen {
public:
    SaveScreen(Game& game, bool save) : HitScreen(game), save_(save), opened_(now()) {
        for (int k = 0; k < Tabs; ++k) tabs_[k] = ExeButton::of(button(FirstTab + k));
        newest_ = newest_slot();
        new_fade_.start();
    }

    bool backdrop() const override { return true; }
    int wallpaper() const override { return save_ ? 2 : 3; }
    void begin_close() override {
        if (closing_ < 0) closing_ = now();
        hits_.clear();
        game_.hide_help();
    }
    bool closed() const override { return closing_ >= 0 && now() - closing_ >= slide_frames(); }

    void draw(DrawList& list) override {
        hits_.clear();
        step();
        const double c = bar_counter();
        game_.draw_frame(list, column_frame(save_ ? 532 : 533), 0, title_height() * (c - 1), c);
        for (int i = 0; i < Items; ++i) draw_item(list, i);
        const double y = bar_y(c);
        game_.draw_frame(list, column_frame(418), 0, y, c);
        for (int k = 0; k < Tabs; ++k) {
            const Json d = button(FirstTab + k);
            tabs_[k].draw(game_, list, d["X"].as_double(), y + d["Y"].as_double(), k < Pages ? k == g_page : mode_ == k - Pages + 1,
                          static_cast<int>(256 * c));
        }
    }

    // The save panel in play: the first saves of the list, one small item each (0x5fe590 draws the pointed one's).
    void draw_docked(DrawList& list, double x, double alpha) override {
        docked_ = true;
        dock_x_ = x;
        hits_.clear();
        step();
        for (int i = 0; i < Items; ++i) {
            const Json d = button(FirstPanelItem + i);
            const double ix = x + d["X"].as_double(), iy = d["Y"].as_double();
            const int slot = g_panel_first + i + 1;
            const int frame = column_frame(game_.engine().slot_protected(slot) ? 354 : 353);
            game_.draw_frame(list, frame, ix, iy, alpha);
            game_.draw_frame_blit(list, frame, ix, iy, 0x2000, glow_colour(game_.profile(), 256 * glow_[i] / GlowFrames, pulse_));
            draw_number(list, slot, 425, ix + 16, iy + 25, alpha, glow_[i], true);
            if (slot == newest_) draw_new(list, 457, ix + 15, iy + 24, alpha);
        }
        if (hovered_ >= 0) draw_panel(list, g_panel_first + hovered_ + 1, button(FirstPanelItem + hovered_)["Y"].as_double() + 25, alpha);
    }

    void pointer(int type, double x, double y, int button_id) override {
        if (closing_ >= 0) return;
        px_ = x, py_ = y;
        hover();
        if (docked_) {
            if (type != 1 || hovered_ < 0) return;
            const int slot = g_panel_first + hovered_ + 1;
            if (button_id == 0 && game_.can_save()) save(slot);
            else if (button_id == 1) load(slot);
            return;
        }
        if (type == 0) {
            const int tab = tab_at(x, y);
            for (int k = 0; k < Tabs; ++k) {
                if (k == tab && !tabs_[k].hovered) game_.play_system_se(0);
                tabs_[k].hovered = k == tab;
            }
            game_.show_help(tab >= 0 ? button(FirstTab + tab)["Help"].as_string() : "", x, y);
        } else if (type == 1 && button_id == 1) {
            if (mode_ == 0) return close();
            leave_mode();
            game_.play_system_se(2);
        } else if (type == 1 && button_id == 0) {
            if (const int tab = tab_at(x, y); tab >= 0) press_tab(tab);
            else if (hovered_ >= 0) click_item(slot_of(hovered_));
        }
    }

    // In the panel the wheel on a save protects it or lifts that; in the list it turns the page.
    void wheel(double dy) override {
        if (closing_ >= 0) return;
        if (!docked_) return set_page(std::clamp(g_page + (dy < 0 ? 1 : -1), 0, Pages - 1));
        if (hovered_ < 0) {
            g_panel_first = std::clamp(g_panel_first + (dy < 0 ? 1 : -1), 0, ManualPages * Items - Items);
            return;
        }
        const int slot = g_panel_first + hovered_ + 1;
        game_.engine().set_slot_protected(slot, !game_.engine().slot_protected(slot));
        game_.play_system_se(1);
    }

private:
    // Button.dat: the twelve items' places (38-49), the page buttons (80-89 the saves, 90-91 the autosaves, 92 the quick
    // saves), move, delete and edit (93-95), and the panel's items (16-27).
    static constexpr int Items = 12, ManualPages = 10, Pages = 13, Tabs = 16, FirstItem = 38, FirstTab = 80, FirstPanelItem = 16;
    static constexpr int GlowFrames = 8;

    int64_t now() const { return game_.now() * 60 / 1000; }
    static int slide_frames() { return menu_frames(1, 1); }
    static int bar_frames() { return menu_frames(8, 16); }

    Json button(int row) const { return game_.button_def(kParfaitRemakeButtonRows + row); }
    int number(int column) const { return game_.profile().number(kParfaitRemakeSystemColumns + column, 0); }
    int column_frame(int column) const { return game_.interface_frame(number(column)); }

    static int slot_of_page(int page, int i) {
        if (page < ManualPages) return page * Items + i + 1;
        if (page < Pages - 1) return kParfaitRemakeFirstAutosave + (page - ManualPages) * Items + i;
        return kParfaitRemakeFirstQuickSave + i;
    }
    static int slot_of(int i) { return slot_of_page(g_page, i); }
    // How the game's lines name a save.
    std::string slot_name(int slot) const {
        if (slot >= kParfaitRemakeFirstQuickSave) return "QUICK " + std::to_string(slot - kParfaitRemakeFirstQuickSave + 1);
        if (slot >= kParfaitRemakeFirstAutosave) return "AUTO " + std::to_string(slot - kParfaitRemakeFirstAutosave + 1);
        return std::to_string(slot);
    }

    double bar_counter() const {
        int64_t open = std::min<int64_t>(bar_frames(), (closing_ < 0 ? now() : closing_) - opened_);
        if (closing_ >= 0) open = std::max<int64_t>(0, open - (now() - closing_));
        return static_cast<double>(open) / bar_frames();
    }
    double title_height() const { return frame_height(column_frame(532)); }
    double bar_y(double c) const { return H - frame_height(column_frame(418)) * c; }
    double frame_height(int frame) const {
        double h = 0;
        for (const auto& piece : game_.frame_pieces(frame)) h = std::max(h, piece.dy + piece.dh);
        return h;
    }

    // The items come in from the right one after another and leave together, as in マジこい！.
    double item_slide(int i) const {
        const int frames = slide_frames();
        if (closing_ >= 0) return W * std::min<int64_t>(frames, now() - closing_) / frames;
        const int wait = std::max(1, (32 - menu_speed()) * i / 16);
        return W - W * std::clamp<int64_t>(now() - opened_ - wait, 0, frames) / frames;
    }

    int tab_at(double x, double y) {
        const double by = bar_y(bar_counter());
        for (int k = 0; k < Tabs; ++k) {
            const Json d = button(FirstTab + k);
            if (tabs_[k].hit(game_, d["X"].as_double(), by + d["Y"].as_double(), x, y)) return k;
        }
        return -1;
    }

    void hover() {
        hovered_ = -1;
        for (int i = 0; i < Items; ++i) {
            const Json d = button((docked_ ? FirstPanelItem : FirstItem) + i);
            const double x = d["X"].as_double(), y = d["Y"].as_double();
            if (docked_ ? hot(dock_x_ + x, y, 28, 48) : hot(x, y, number(421), number(422))) hovered_ = i;
        }
    }

    void step() {
        if (frame_ < 0) frame_ = now();
        for (; frame_ < now(); ++frame_) {
            new_fade_.step();
            for (auto& t : tabs_) t.step();
            pulse_ = (pulse_ + 1) % 64;
            for (int i = 0; i < Items; ++i) glow_[i] = std::clamp(glow_[i] + (i == hovered_ ? 1 : -1), 0, GlowFrames);
        }
    }

    // The save's texts use fonts of their own (17 the event's name, 14 the comment, 15 the date, 16 no data) with the
    // outline the player chose for messages (0x614120).
    TextStyle font(int group, uint32_t rgb, double width) const {
        const GameProfile& p = game_.profile();
        TextStyle s;
        s.char_width = p.number(kParfaitRemakeSystemColumns + 751 + 8 * group, 16);
        s.font_size = p.number(kParfaitRemakeSystemColumns + 752 + 8 * group, 19);
        s.row_pitch = s.font_size + p.number(kParfaitRemakeSystemColumns + 754 + 8 * group, 0);
        s.max_row_width = width;
        s.top = s.bottom = 0xFF000000u | rgb;
        s.gradient = false;
        s.outline = std::clamp(game_.settings().option(144), 0, 2);
        return s;
    }
    uint32_t colour(int column) const {
        return static_cast<uint32_t>(number(column)) << 16 | static_cast<uint32_t>(number(column + 1)) << 8 |
               static_cast<uint32_t>(number(column + 2));
    }

    // One digit at x + 19, two at 15 and 24, three at 10, 19 and 28 (0x6030fb); in the panel centred on x.
    void draw_number(DrawList& list, int n, int first, double x, double y, double alpha, int glow, bool centred = false) {
        static const int place[3][3] = {{19}, {15, 24}, {10, 19, 28}};
        const std::string digits = std::to_string(n);
        const int count = std::min<int>(static_cast<int>(digits.size()), 3);
        for (int k = 0; k < count; ++k) {
            const int frame = column_frame(first + digits[k] - '0');
            const double dx = x + place[count - 1][k] - (centred ? 19 : 0);
            game_.draw_frame(list, frame, dx, y, alpha);
            game_.draw_frame_blit(list, frame, dx, y, 0x2000, glow_colour(game_.profile(), 256 * glow / GlowFrames, pulse_));
        }
    }

    // NEW on the last save (0x605720): half the panel's width in, half way down the item.
    void draw_new(DrawList& list, int column, double x, double y, double alpha) {
        const int bob = counter_cos(static_cast<int>(frame_ % 48), 48, -4, 4);
        game_.draw_frame(list, column_frame(column), x, y + bob,
                         alpha * std::min(1.0, new_fade_.t / static_cast<double>(new_fade_.total)));
    }

    // What an item and the panel's info share: event, line, thumbnail, comment, date (0x6040f0).
    void draw_contents(DrawList& list, int slot, double x, double y, double width, double name_x, double alpha) {
        const Json info = game_.engine().save_info(slot);
        const double tx = x + number(465), ty = y + number(466);
        const double text_x = x + number(472), text_width = width - number(472) - 8;
        if (info.is_null()) {
            game_.draw_frame(list, column_frame(459), tx, ty, alpha);
            draw_text(list, game_.program_text("<<　ＮＯ　ＤＡＴＡ　>>"), font(16, colour(715), text_width + 16), text_x,
                      y + number(473), alpha);
            return;
        }
        std::string name = info["EventName"].as_string();
        if (name.empty()) name = info["EventTitle"].as_string();
        draw_text(list, name.empty() ? "－" : name, font(17, colour(703), width), x + name_x, y + 5, alpha);
        const uint32_t line = static_cast<uint32_t>(alpha * 255) << 24 | colour(721);
        game_.fill(list, x + 8, y + number(752 + 8 * 17) + 10, width - 16, 1, line);
        const std::string thumb = game_.thumbnail_path(slot);
        std::error_code ec;
        if (std::filesystem::exists(std::filesystem::u8path(thumb), ec))
            game_.draw_texture(list, {"", thumb + "|" + std::to_string(thumb_version_), false, {}}, tx, ty, number(467), number(468), alpha);
        else
            game_.draw_frame(list, column_frame(459), tx, ty, alpha);
        game_.draw_frame(list, column_frame(460), tx, ty, alpha);
        const TextStyle comment = font(14, colour(709), text_width);
        // As much of it as column 475's rows hold (0x602b85).
        const int row = static_cast<int>(text_width * 4 / (2 * comment.char_width)) / 2;
        draw_text(list, cut(info["Summary"].as_string(), row * 2 * number(475)), comment, text_x, y + number(473), alpha);
        draw_text(list, date(info["Time"].as_string()), font(15, colour(712), W), x + number(476), y + number(477), alpha);
    }

    void draw_item(DrawList& list, int i) {
        const Json d = button(FirstItem + i);
        const int slot = slot_of(i);
        const double x = d["X"].as_double() + item_slide(i), y = d["Y"].as_double();
        const int frame = column_frame(game_.engine().slot_protected(slot) ? 424 : 423);
        game_.draw_frame(list, frame, x, y);
        game_.draw_frame_blit(list, frame, x, y, 0x2000, glow_colour(game_.profile(), 256 * glow_[i] / GlowFrames, pulse_));
        draw_contents(list, slot, x, y, number(421), 30 + 8, 1);
        const bool quick = slot >= kParfaitRemakeFirstQuickSave, automatic = !quick && slot >= kParfaitRemakeFirstAutosave;
        draw_number(list, quick ? slot - kParfaitRemakeFirstQuickSave + 1 : automatic ? slot - kParfaitRemakeFirstAutosave + 1 : slot,
                    quick ? 446 : automatic ? 435 : 425, x, y + 15, 1, glow_[i]);
        if (slot == newest_) draw_new(list, 458, x + 15, y + number(422) / 2, 1);
    }

    // The pointed save's info, left of the panel and level with its item.
    void draw_panel(DrawList& list, int slot, double middle, double alpha) {
        const double w = number(421), h = number(422);
        const double x = dock_x_ - 2 - w, y = std::clamp(middle - h / 2, 8.0, H - 8 - h);
        draw_info_chip(game_, list, game_.profile(), static_cast<int>(x + w / 2), static_cast<int>(y + h / 2), static_cast<int>(w),
                       static_cast<int>(h), 0x100, alpha);
        draw_contents(list, slot, x, y, w, 8, alpha);
    }

    // The text's first bytes, counted as cp932.
    static std::string cut(const std::string& text, int bytes) {
        std::string out;
        for (char32_t ch : utf8_to_utf32(text)) {
            bytes -= ch < 0x80 || (ch >= 0xFF61 && ch <= 0xFF9F) ? 1 : 2;
            if (bytes < 0) break;
            out += utf32_to_utf8(std::u32string(1, ch));
        }
        return out;
    }

    static std::string date(std::string iso) { // "%d/%02d/%02d %02d:%02d:%02d" (0x604a55)
        if (iso.size() < 19) return iso;
        iso.resize(19);
        iso[4] = iso[7] = '/', iso[10] = ' ';
        return iso;
    }

    int newest_slot() const {
        int best = -1;
        std::string best_time;
        for (int page = 0; page < Pages; ++page)
            for (int i = 0; i < Items; ++i) {
                const Json info = game_.engine().save_info(slot_of_page(page, i));
                if (info.is_null() || info["Time"].as_string() <= best_time) continue;
                best = slot_of_page(page, i), best_time = info["Time"].as_string();
            }
        return best;
    }

    void set_page(int page) {
        if (page == g_page) return;
        g_page = page;
        hover();
    }
    void press_tab(int k) {
        game_.play_system_se(1);
        if (k < Pages) return set_page(k);
        const int mode = k - Pages + 1;
        if (mode_ == mode) return leave_mode();
        mode_ = mode, source_ = -1;
        static const char* const prompts[] = {"移動（入れ替え）するデータを選択してください", "削除するデータを選択してください",
                                              "コメントを編集するデータを選択してください"};
        game_.info(game_.program_text(prompts[mode - 1]), true);
    }
    void leave_mode() {
        mode_ = 0, source_ = -1;
        game_.info("");
    }

    void click_item(int slot) {
        if (mode_ == 0) return save_ ? save(slot) : load(slot);
        if (game_.engine().slot_protected(slot)) return game_.play_system_se(3);
        if (mode_ == 1) {
            if (source_ < 0) {
                source_ = slot;
                game_.info(game_.program_text("移動（入れ替え）先のデータを選択してください"), true);
            } else if (slot != source_) {
                auto again = [this] {
                    source_ = -1;
                    game_.info(game_.program_text("移動（入れ替え）するデータを選択してください"), true);
                };
                game_.confirm(2, [this, from = source_, slot, again] {
                    game_.swap_slots(from, slot);
                    changed();
                    again();
                }, again);
            }
            return;
        }
        const Json info = game_.engine().save_info(slot);
        if (info.is_null()) return;
        if (mode_ == 2) {
            game_.confirm(3, [this, slot] {
                game_.delete_slot(slot);
                changed();
            });
            return;
        }
        const Json d = button(FirstItem + hovered_);
        const TextStyle s = font(14, 0, 0);
        const double width = number(421) - number(472) - 8;
        game_.edit_text(d["X"].as_double() + number(472) - 2, d["Y"].as_double() + number(473) - 2, width + 4, s.font_size + 4,
                        info["Summary"].as_string(), number(474), [this, slot](bool ok, const std::string& text) {
                            if (ok) game_.engine().set_save_comment(slot, cut(text, number(474)));
                        });
    }
    void changed() {
        newest_ = newest_slot();
        ++thumb_version_;
        game_.play_system_se(5);
    }

    void save(int slot) {
        if (slot >= kParfaitRemakeFirstAutosave) return game_.play_system_se(3); // only the game writes those
        if (game_.engine().slot_protected(slot)) return game_.info(game_.program_text("このデータは保護されています"), false, true);
        game_.confirm(0, [this, slot] {
            if (!game_.save_slot(slot)) return;
            changed();
            game_.info(game_.program_text("%d番にセーブしました", slot));
        }, nullptr, !docked_);
    }
    void load(int slot) {
        if (game_.engine().save_info(slot).is_null()) {
            game_.info(slot_name(slot) + game_.program_text("番にはセーブされていません"));
            game_.play_system_se(3);
            return;
        }
        game_.play_system_se(1);
        game_.confirm(1, [this, &game = game_, slot, docked = docked_] {
            if (!docked) {
                on_close = nullptr;  // the caller is not resumed after a load
                game.close_screen(); // destroys this screen
            }
            game.load_slot(slot);
        }, nullptr, !docked_);
    }

    bool save_, docked_ = false;
    int64_t opened_, closing_ = -1, frame_ = -1;
    double dock_x_ = 0;
    ExeButton tabs_[Tabs];
    int glow_[Items] = {}, pulse_ = 0, hovered_ = -1;
    int mode_ = 0, source_ = -1; // 1 move, 2 delete, 3 edit; the save to move
    int newest_ = -1, thumb_version_ = 0;
    Mode2Counter new_fade_;
};

} // namespace

std::unique_ptr<GameScreen> make_parfait_remake_save_screen(Game& game, bool save) {
    return std::make_unique<SaveScreen>(game, save);
}

} // namespace nexas
