#include "program_text.h"

#include "exe_image.h"
#include "text.h"

#include <algorithm>
#include <filesystem>

namespace nexas {

// EXE まじこい.exe (built 2009-08-12): where its texts are.
static const struct {
    uint32_t address;
    const char* japanese;
} kTexts[] = {
    {0x55125c, "／（テンキー）"}, {0x55126c, "，（テンキー）"}, {0x55127c, "："}, {0x551280, "＠"}, {0x551284, "＾"},
    {0x551288, "＝（テンキー）"}, {0x55129c, "Ｆ１２"}, {0x5512a4, "Ｆ１１"}, {0x5512ac, "．（テンキー）"}, {0x5512bc, "０（テンキー）"},
    {0x5512cc, "３（テンキー）"}, {0x5512dc, "２（テンキー）"}, {0x5512ec, "１（テンキー）"}, {0x5512fc, "＋（テンキー）"},
    {0x55130c, "６（テンキー）"}, {0x55131c, "５（テンキー）"}, {0x55132c, "４（テンキー）"}, {0x55133c, "－（テンキー）"},
    {0x55134c, "９（テンキー）"}, {0x55135c, "８（テンキー）"}, {0x55136c, "７（テンキー）"}, {0x55137c, "Ｆ１０"}, {0x551384, "Ｆ９"},
    {0x55138c, "Ｆ８"}, {0x551394, "Ｆ７"}, {0x55139c, "Ｆ６"}, {0x5513a4, "Ｆ５"}, {0x5513ac, "Ｆ４"}, {0x5513b4, "Ｆ３"},
    {0x5513bc, "Ｆ２"}, {0x5513c4, "Ｆ１"}, {0x5513cc, "＊（テンキー）"}, {0x5513dc, "／"}, {0x5513e0, "．"}, {0x5513e4, "，"},
    {0x5513e8, "Ｍ"}, {0x5513ec, "Ｎ"}, {0x5513f0, "Ｂ"}, {0x5513f4, "Ｃ"}, {0x5513f8, "Ｘ"}, {0x5513fc, "Ｚ"},
    {0x551400, "バックスラッシュ"}, {0x551414, "；"}, {0x551418, "Ｌ"}, {0x55141c, "Ｋ"}, {0x551420, "Ｊ"}, {0x551424, "Ｈ"},
    {0x551428, "Ｇ"}, {0x55142c, "Ｆ"}, {0x551430, "Ｄ"}, {0x551434, "Ｓ"}, {0x551438, "Ａ"}, {0x55143c, "］"},
    {0x551440, "［"}, {0x551444, "Ｐ"}, {0x551448, "Ｏ"}, {0x55144c, "Ｉ"}, {0x551450, "Ｕ"}, {0x551454, "Ｙ"},
    {0x551458, "Ｔ"}, {0x55145c, "Ｒ"}, {0x551460, "Ｅ"}, {0x551464, "Ｗ"}, {0x551468, "Ｑ"}, {0x55146c, "＝"},
    {0x551470, "－"}, {0x551474, "０"}, {0x551478, "９"}, {0x55147c, "８"}, {0x551480, "７"}, {0x551484, "６"},
    {0x551488, "５"}, {0x55148c, "４"}, {0x551490, "３"}, {0x551494, "２"}, {0x551498, "１"}, {0x551f5c, "未読文で停止しました"},
    {0x551f74, "次の選択肢まで進みました"}, {0x551f90, "%d番をロードしました"}, {0x551fa8, "AUTO %d番をロードしました"}, {0x551fc4, "%d番にセーブしました"},
    {0x551fdc, "移動（入れ替え）するデータを選択してください"}, {0x552014, "ボイスがありません"}, {0x552028, "これ以上戻れません"},
    {0x552074, "未読文はスキップできません"}, {0x552108, "削除するデータを選択してください"}, {0x55212c, "コメントを編集するデータを選択してください"},
    {0x552158, "移動（入れ替え）先のデータを選択してください"}, {0x552188, "このデータは保護されています"}, {0x5521a8, "%d番にはセーブされていません"},
    {0x5521c8, "AUTO %d番にはセーブされていません"}, {0x5521ec, "ジョイパッドが無効になっています"}, {0x552758, "このデータの保護は解除できません"},
    {0x5531f4, "【"}, {0x5531f8, "】"}, {0x55320c, "オートセーブしました"}, {0x553240, "♪"}, {0x554120, "<<　ＮＯ　ＤＡＴＡ　>>"},
    {0x5544cc, "【選択肢】@n"}, {0x5544dc, "＞"},
};

// EXE Aozora.exe (built 2006, timestamp 0x449f429a): UI texts translated in CK-GAL Simplified Chinese patch (青空.exe).
static const struct {
    uint32_t address;
    const char* japanese;
    const char* chinese_fallback;
} kAozoraTexts[] = {
    {0x4808d4, "バッドエンディング", "ＢＡＤ　ＥＤＩＮＧ"},
    {0x4808e8, "エキストライベント", "附加事件"},
    {0x4808e8, "特別イベント", "附加事件"},
    {0x4808fc, "グランドエンディング", "ＧＯＯＤ　ＥＤＩＮＧ"},
    {0x480914, "エピローグ", "结局"},
    {0x480920, "キャラルートイベント", "角色线事件"},
    {0x480938, "条件付き強制イベント", "带条件的强制事件"},
    {0x480950, "強制イベント", "强制事件"},
    {0x480960, "重要イベント", "重要事件"},
    {0x480970, "通常イベント", "通常事件"},
    {0x480c08, "一度も見たことがないシーンです", "未曾出现过的场景"},
    {0x480c28, "一度も聞いたことがない曲です", "未曾出现过的曲子"},
    {0x480c48, "一度も見たことがないＣＧです", "未曾出现过的ＣＧ"},
    {0x480d6c, "AUTO %d番をロードしました", "AUTO %d号存档读取完毕"},
    {0x480d88, "%d番をロードしました", "%d号存档读取完毕"},
    {0x480da0, "次の選択肢まで進みました", "快进到下一个选择肢"},
    {0x480dbc, "未読文で停止しました", "遇到未读文本停止快进"},
    {0x480dd4, "強制的に停止しました", "强制停止"},
    {0x480dec, "一つ前の選択肢に戻りました", "回到前一个选择肢"},
    {0x480e08, "%d番にセーブしました", "%d号存档储存完毕"},
    {0x480e28, "に保存しました", "保存完毕"},
    {0x480f74, "クリアしないと使用できません", "没有通关是无法使用的喔～"},
    {0x4811a4, "オートセーブ専用です", "自动存档专用"},
    {0x4811bc, "AUTO %d番にはセーブされていません", "AUTO %d号没有存档数据"},
    {0x4811e0, "%d番にはセーブされていません", "%d号没有存档数据"},
    {0x481200, "これ以上スクロールできません", "无法继续向上（下）滚动"},
    {0x481220, "ｲﾍﾞﾝﾄﾓｰﾄﾞでは使用できません", "事件模式中不能使用此功能"},
    {0x48123c, "回想モードでは使用できません", "回想模式不能使用"},
    {0x48125c, "未読文はスキップできません", "不能快进未读文本"},
    {0x481278, "選択肢では使用できません", "选择肢处不能使用"},
    {0x481294, "バックログが存在しません", "备份记录不存在"},
    {0x4812b0, "これ以上戻れません", "无法返回"},
    {0x4812c4, "ボイスがありません", "没有音声"},
    {0x48244c, "】", "】"},
    {0x482450, "【", "【"},
    {0x482454, "オートセーブしました", "自动存档完毕"},
    {0x482500, "ゲームを終了しますか？", "确定要结束游戏吗？"},
    {0x4825c8, "※Ａボタンでセーブ@n　Ｂボタンでロード", "※Ａ键存档@n　Ｂ键读档"},
    {0x4825f0, "※左クリックでセーブ@n　右クリックでロード", "※单击滑鼠左键保存@n　单击滑鼠右键读取"},
    {0x48261c, "<<　ＮＯ　ＤＡＴＡ　>>", "<<　ＮＯ　ＤＡＴＡ　>>"},
    {0x482728, "＞", "＞"},
    {0x48272c, "【選択肢】@n", "【选择肢】@n"},
};

ProgramText::ProgramText(const std::string& path) {
    const ExeImage exe(path);
    if (exe.built() != 0x4a82609f) return;
    // 0x454b29: cmp byte [eax + 0x17], 0x80: the font list takes the fonts of the Japanese character set; the English
    // program compares with 0 there (Western).
    const uint8_t* charset = exe.at(0x454b29);
    if (!charset || charset[0] != 0x80 || charset[1] != 0x78 || charset[2] != 0x17 || charset[3] != 0) return;
    latin_ = true;
    for (const auto& t : kTexts) {
        const std::string text = exe.string_at(t.address);
        // One left in Japanese stays as it is.
        const bool translated = std::all_of(text.begin(), text.end(), [](char ch) {
            const auto c = static_cast<unsigned char>(ch);
            return (c >= 0x20 && c < 0x7f) || (c >= 0xa1 && c <= 0xdf);
        });
        if (translated) texts_[t.japanese] = sjis_to_utf8_strict(text);
    }
}

ProgramText ProgramText::for_aozora(const std::string& game_dir, bool gbk_fallback) {
    ProgramText pt;
    namespace fs = std::filesystem;
    std::error_code ec;
    auto u8_dir =
#if defined(__cpp_char8_t)
        fs::path(std::u8string(game_dir.begin(), game_dir.end()));
#else
        fs::u8path(game_dir);
#endif
    bool loaded_from_exe = false;
    for (const auto& entry : fs::directory_iterator(u8_dir, ec)) {
        if (!entry.is_regular_file(ec)) continue;
        std::string ext;
#if defined(__cpp_char8_t)
        auto s = entry.path().extension().u8string();
        ext.assign(s.begin(), s.end());
#else
        ext = entry.path().extension().u8string();
#endif
        for (char& c : ext)
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        if (ext != ".exe") continue;
        std::string full;
#if defined(__cpp_char8_t)
        auto fp = entry.path().u8string();
        full.assign(fp.begin(), fp.end());
#else
        full = entry.path().u8string();
#endif
        const ExeImage exe(full);
        if (exe.built() != 0x449f429au) continue;
        const uint8_t* charset = exe.at(0x403a39);
        if (!charset || *charset != 0x86u) continue;
        for (const auto& t : kAozoraTexts) {
            const std::string raw = exe.string_at(t.address);
            if (!raw.empty()) pt.texts_[t.japanese] = gbk_to_utf8(raw);
        }
        loaded_from_exe = true;
        break;
    }
    if (!loaded_from_exe && gbk_fallback) {
        for (const auto& t : kAozoraTexts)
            pt.texts_[t.japanese] = t.chinese_fallback;
    }
    return pt;
}

const std::string& ProgramText::get(const std::string& japanese) const {
    auto it = texts_.find(japanese);
    return it != texts_.end() ? it->second : japanese;
}

} // namespace nexas
