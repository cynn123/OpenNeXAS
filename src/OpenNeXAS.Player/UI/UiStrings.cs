using System.Globalization;

namespace OpenNeXAS.Player.UI;

/// <summary>
/// UI strings in Simplified Chinese, Vietnamese, English and Japanese.
/// </summary>
public static class UiStrings
{
    public static string CurrentCode { get; private set; } = "zh";

    public static IReadOnlyList<(string Code, string Name)> Languages { get; } =
    [
        ("auto", "跟随系统 / Auto"),
        ("zh", "简体中文"),
        ("en", "English"),
        ("ja", "日本語"),
        ("vi", "Tiếng Việt"),
    ];

    public static void Apply(string? code)
    {
        if (string.IsNullOrWhiteSpace(code) || code == "auto")
        {
            string iso = CultureInfo.CurrentUICulture.TwoLetterISOLanguageName.ToLowerInvariant();
            CurrentCode = iso is "zh" or "vi" or "ja" or "en" ? iso : "zh";
        }
        else
        {
            CurrentCode = code is "zh" or "vi" or "ja" or "en" ? code : "zh";
        }
    }

    private static string T(string zh, string vi, string en, string ja) => CurrentCode switch
    {
        "zh" => zh,
        "vi" => vi,
        "ja" => ja,
        _ => en,
    };

    // Standalone / single-game strings
    public static string AppTitle => T("青空下的约定", "Kono Aozora ni Yakusoku o", "Kono Aozora ni Yakusoku o", "この青空に約束を―");
    public static string Home => T("主页", "Trang chủ", "Home", "ホーム");
    public static string BackToHome => T("← 返回主页", "← Quay lại", "← Back", "← 戻る");
    public static string StandaloneBadge => T("简体中文专版 · OpenNeXAS 引擎", "Bản chuyên dụng · OpenNeXAS", "Dedicated Edition · OpenNeXAS", "専用版 · OpenNeXAS");
    public static string InitTitle => T("青空下的约定", "Kono Aozora ni Yakusoku o", "Kono Aozora ni Yakusoku o", "この青空に約束を―");
    public static string InitNeedPack => T(
        "首次启动请导入《青空下的约定》游戏数据包（.zip 压缩包）。解压完成后即可直接游玩，源压缩包可安全删除。",
        "Lần đầu khởi chạy, hãy chọn gói dữ liệu game (.zip). Sau khi giải nén bạn có thể xóa file .zip gốc.",
        "First launch: please select the game data pack (.zip). Once extracted, you can safely delete the original .zip.",
        "初回起動時はゲームデータパック（.zip）を選択してください。展開後は元の .zip を削除できます。");
    public static string InitSelectZip => T("选择游戏数据包 (.zip)", "Chọn gói dữ liệu (.zip)", "Select Data Pack (.zip)", "データパックを選択 (.zip)");
    public static string InitPreparing => T("正在解压游戏数据包（仅首次导入需要，请保持前台运行）…", "Đang giải nén dữ liệu game (chỉ lần đầu)…", "Extracting game data pack (first import only)…", "ゲームデータを展開しています（初回のみ）…");
    public static string InitFileProgress => T("正在解压：{0}（{1} / {2}）", "Đang giải nén: {0} ({1} / {2})", "Extracting: {0} ({1} / {2})", "展開中: {0} ({1} / {2})");
    public static string InitFailed => T("数据包导入失败：{0}", "Nhập dữ liệu thất bại: {0}", "Failed to import data pack: {0}", "データのインポートに失敗しました: {0}");
    public static string InitRetry => T("重新选择数据包 (.zip)", "Chọn lại gói (.zip)", "Select Data Pack Again (.zip)", "データパックを再選択 (.zip)");
    public static string InitInvalidPack => T("所选压缩包内未找到有效的《青空下的约定》资源文件（缺少 Script.pac 或 CK-GAL2.pac）。", "File .zip không chứa dữ liệu hợp lệ (thiếu Script.pac / CK-GAL2.pac).", "Selected ZIP does not contain valid game files (missing Script.pac or CK-GAL2.pac).", "選択したZIPに有効なゲームファイルが含まれていません。");
    public static string ReimportDataPack => T("重新导入游戏数据包", "Nhập lại gói dữ liệu (.zip)", "Re-import data pack (.zip)", "データパックを再インポート");
    public static string ReimportDataPackHelp => T("从手机存储重新选择 .zip 数据包解压覆盖游戏资源（不会影响已有存档）。", "Chọn lại file .zip để giải nén lại dữ liệu game (không ảnh hưởng save).", "Select a .zip data pack to re-extract game files (your saves are kept).", "ZIPデータパックを再選択してゲームファイルを再展開します（セーブは保持されます）。");
    public static string ReimportButton => T("选择 ZIP 导入", "Chọn ZIP", "Import ZIP", "ZIPを選択");

    // Navigation & library
    public static string Library => T("游戏库", "Thư viện", "Library", "ライブラリ");
    public static string AddGame => T("添加游戏…", "Thêm game…", "Add games…", "ゲームを追加…");
    public static string Settings => T("基础设置", "Cài đặt", "Settings", "設定");
    public static string SearchGames => T("搜索游戏… (Ctrl+F)", "Tìm kiếm game… (Ctrl+F)", "Search games… (Ctrl+F)", "ゲームを検索… (Ctrl+F)");
    public static string OrderRecent => T("最近游玩", "Gần đây", "Recent", "最近プレイ");
    public static string OrderByName => T("名称 A–Z", "Tên A–Z", "Name A–Z", "名前順");
    public static string OrderTip => T("切换排序方式", "Đổi thứ tự sắp xếp", "Change sort order", "並び順を切り替え");
    public static string NoGamesYet => T("尚未加载游戏数据。", "Chưa có game nào trong thư viện.", "No games in your library yet.", "ライブラリにゲームがありません。");
    public static string NoGamesMatch => T("没有找到匹配的游戏。", "Không tìm thấy game nào khớp từ khóa.", "No games match your search.", "検索に一致するゲームがありません。");
    public static string WelcomeText => T(
        "正在准备《青空下的约定》游戏数据，请稍候。",
        "Chọn thư mục chứa game NeXAS để bắt đầu.",
        "Preparing Kono Aozora ni Yakusoku o.",
        "この青空に約束を― を準備しています。");
    public static string Continue => T("继续游玩", "Tiếp tục", "Continue", "つづきから");
    public static string Play => T("开始游戏", "Chơi", "Play", "プレイ");
    public static string PlayGame => T("开始 {0}", "Chơi {0}", "Play {0}", "{0} をプレイ");
    public static string More => T("更多选项", "Tùy chọn khác", "More options", "その他");
    public static string OpenSaveFolder => T("打开存档目录", "Mở thư mục lưu (Save)", "Open save folder", "セーブフォルダを開く");
    public static string OpenGameFolder => T("打开游戏目录", "Mở thư mục game", "Open game folder", "ゲームフォルダを開く");
    public static string UnlockAll => T("全开放模式 (Unlock All)", "Mở khóa tất cả (Unlock All)", "Unlock All", "全開放 (Unlock All)");
    public static string UnlockAllHelp => T(
        "开启后可在标题画面直接鉴赏全部 CG、音乐、回想、事件与特典（不修改真实存档）。",
        "Mở toàn bộ CG, Music, Replay, Event & Extra ở màn hình Title (không sửa save thật).",
        "Unlocks all CG, Music, Replay, Event & Title Extra without modifying your real save.",
        "実際のセーブを変更せずに全CG・BGM・回想・イベント・Extraを開放します。");
    public static string UnlockAllBadge => T("★ 全开放", "★ Unlock All", "★ Unlock All", "★ 全開放");
    public static string RemoveMenu => T("从库中移除…", "Xóa khỏi thư viện…", "Remove…", "削除…");
    public static string BackToLibrary => PlayerUiSettings.SingleGameMode ? BackToHome : T("← 游戏库", "← Thư viện", "← Library", "← ライブラリ");
    public static string SelectGameFolder => T("选择 NeXAS 游戏目录", "Chọn thư mục game NeXAS", "Select a NeXAS game folder", "NeXASゲームのフォルダを選択");
    public static string AddedGames => T("已添加 {0} 个游戏。", "Đã thêm {0} game vào thư viện.", "Added {0} game(s) to library.", "{0} 本のゲームを追加しました。");
    public static string NoNexasFound => T("未在目标目录找到 NeXAS .pac 资源包。", "Không tìm thấy gói .pac NeXAS nào trong thư mục đã chọn.", "No NeXAS .pac archives found in the selected folder.", "選択したフォルダにNeXASの .pac が見つかりません。");
    public static string FolderNoLocalPath => T("该目录没有本地文件路径。", "Thư mục này không có đường dẫn cục bộ.", "This folder has no local file path.", "このフォルダにはローカルパスがありません。");

    // Facts & sizes
    public static string PlayedWhen => T("上次游玩：{0}", "Chơi gần nhất: {0}", "Last played {0}", "最終プレイ: {0}");
    public static string NotPlayedYet => T("尚未开始游玩", "Chưa chơi lần nào", "Not played yet", "未プレイ");
    public static string FolderGone => T("未找到游戏数据目录", "Không tìm thấy thư mục game", "Game folder not found", "フォルダが見つかりません");
    public static string FolderGoneMessage => T("无法找到 {0} 的数据目录：\n{1}", "Không tìm thấy thư mục của {0}:\n{1}", "Could not find folder for {0}:\n{1}", "{0} のフォルダが見つかりません:\n{1}");
    public static string PlayTimeUnderMinute => T("累计游玩：不足 1 分钟", "Thời gian chơi: dưới 1 phút", "Played under a minute", "プレイ時間: 1分未満");
    public static string PlayTime => T("累计游玩：{0}", "Thời gian chơi: {0}", "Played {0}", "プレイ時間: {0}");
    public static string Measuring => T("正在统计占用空间…", "Đang tính dung lượng…", "Measuring size…", "サイズを計算中…");
    public static string SavesSize => T("存档：{0}", "Save: {0}", "Saves: {0}", "セーブ: {0}");
    public static string NoSavesYet => T("暂无存档", "Chưa có save", "No saves yet", "セーブなし");
    public static string SavesOnly => T("仅保留存档：{0}", "Chỉ còn save: {0}", "Saves only: {0}", "セーブのみ: {0}");
    public static string SizeBytes => T("{0} B", "{0} B", "{0} B", "{0} B");
    public static string AgoJustNow => T("刚刚", "vừa xong", "just now", "たった今");
    public static string AgoMinute => T("1 分钟前", "1 phút trước", "1 minute ago", "1分前");
    public static string AgoMinutes => T("{0} 分钟前", "{0} phút trước", "{0} minutes ago", "{0}分前");
    public static string AgoHour => T("1 小时前", "1 giờ trước", "1 hour ago", "1時間前");
    public static string AgoHours => T("{0} 小时前", "{0} giờ trước", "{0} hours ago", "{0}時間前");
    public static string AgoYesterday => T("昨天", "hôm qua", "yesterday", "昨日");
    public static string AgoDays => T("{0} 天前", "{0} ngày trước", "{0} days ago", "{0}日前");
    public static string AgoDate => T("{0}", "ngày {0}", "on {0}", "{0}");
    public static string DurationMinutes => T("{0} 分钟", "{0} phút", "{0} min", "{0}分");
    public static string DurationHours => T("{0} 小时", "{0} giờ", "{0} h", "{0}時間");
    public static string DurationHoursMinutes => T("{0} 小时 {1} 分钟", "{0} giờ {1} phút", "{0} h {1} min", "{0}時間{1}分");

    // Remove dialog & toast
    public static string RemoveTitle => T("移除 {0}？", "Xóa {0}?", "Remove {0}?", "{0} を削除しますか？");
    public static string RemoveListOnly => T("仅从列表移除（保留游戏文件与存档）", "Chỉ gỡ khỏi danh sách (giữ nguyên file game và save)", "Remove from library only (keeps game files and saves)", "ライブラリからのみ削除（ファイルとセーブは残ります）");
    public static string RemoveDelete => T("从存储中彻底删除游戏目录", "Xóa vĩnh viễn thư mục game khỏi ổ đĩa", "Delete game folder from disk", "ゲームフォルダをディスクから削除");
    public static string RemoveDeleteFrees => T("彻底删除游戏目录（释放 {0}）", "Xóa vĩnh viễn thư mục game (giải phóng {0})", "Delete game folder from disk (frees {0})", "ゲームフォルダを削除（{0} 解放）");
    public static string RemoveSaves => T("同时删除存档数据", "Xóa luôn dữ liệu save của game này", "Also delete saves for this game", "セーブデータも削除する");
    public static string RemoveSavesSize => T("同时删除存档数据（{0}）", "Xóa luôn dữ liệu save ({0})", "Also delete saves ({0})", "セーブデータも削除（{0}）");
    public static string Cancel => T("取消", "Hủy", "Cancel", "キャンセル");
    public static string Remove => T("移除", "Gỡ bỏ", "Remove", "削除");
    public static string Delete => T("彻底删除", "Xóa vĩnh viễn", "Delete", "完全削除");
    public static string DeleteSize => T("删除 ({0})", "Xóa ({0})", "Delete ({0})", "削除 ({0})");
    public static string Undo => T("撤销", "Hoàn tác", "Undo", "元に戻す");
    public static string Removed => T("已移除 {0}。", "Đã gỡ {0} khỏi thư viện.", "Removed {0} from library.", "{0} をライブラリから削除しました。");
    public static string Deleting => T("正在删除 {0}…", "Đang xóa {0}…", "Deleting {0}…", "{0} を削除中…");
    public static string Deleted => T("已删除 {0}。", "Đã xóa {0}.", "Deleted {0}.", "{0} を削除しました。");
    public static string DeletedFreed => T("已删除 {0}（释放 {1}）。", "Đã xóa {0} (giải phóng {1}).", "Deleted {0} (freed {1}).", "{0} を削除しました（{1} 解放）。");
    public static string CouldNotOpen => T("无法打开 {0}：{1}", "Không thể mở {0}: {1}", "Could not open {0}: {1}", "{0} を開けませんでした: {1}");

    // Settings
    public static string SettingsNote => T("外观与显示设置会立即生效。", "Thay đổi giao diện có hiệu lực ngay lập tức.", "Appearance changes apply immediately.", "外観の変更はすぐに反映されます。");
    public static string PageAppearance => T("外观与语言", "Giao diện", "Appearance", "外観");
    public static string PageGraphics => T("画面与帧率", "Đồ họa", "Graphics", "グラフィック");
    public static string PageControls => T("触控与操作", "Điều khiển", "Controls", "操作");
    public static string PageStorage => T("存档与调试", "Lưu trữ", "Storage", "ストレージ");
    public static string GroupTheme => T("颜色主题", "Chủ đề màu sắc", "Color theme", "カラーテーマ");
    public static string GroupLanguage => T("界面语言", "Ngôn ngữ", "Language", "言語");
    public static string GroupDisplay => T("显示设置", "Hiển thị", "Display", "表示");
    public static string GroupShortcuts => T("键盘与鼠标操作", "Phím tắt khi chơi", "In-game shortcuts", "プレイ中のショートカット");
    public static string GroupData => T("存档与用户数据", "Dữ liệu người dùng", "User data", "ユーザーデータ");

    public static string Language => T("底层界面语言", "Ngôn ngữ giao diện", "Interface language", "表示言語");
    public static string LanguageHelp => T("应用于启动页、设置页与触控侧边栏。", "Áp dụng cho màn hình chính và cài đặt.", "Applies to the launcher, settings and touch bar.", "ホーム画面・設定・タッチバーに適用されます。");

    public static string ThemeMidnight => T("午夜晴空 (Midnight Sky)", "Midnight Sky", "Midnight Sky", "ミッドナイトスカイ");
    public static string ThemeMidnightHelp => T("深蓝夜空与晴空青高亮点缀。", "Xanh lam đêm sâu & xanh thiên thanh.", "Deep cobalt night with luminous sky-cyan accents.", "深い藍とシアンの標準テーマ。");
    public static string ThemeSkyPaper => T("晴空白纸 (Sky Paper)", "Sky Paper", "Sky Paper", "スカイペーパー");
    public static string ThemeSkyPaperHelp => T("清爽淡蓝浅色主题，适合日间阅读。", "Nền sáng xanh bạc nhẹ dịu cho ban ngày.", "Clean ice-blue light theme for daytime.", "明るく爽やかなライトテーマ。");
    public static string ThemeGraphite => T("石墨暗灰 (Graphite)", "Graphite", "Graphite", "グラファイト");
    public static string ThemeGraphiteHelp => T("低对比中性深灰护眼背景。", "Nền tối trung tính ít tương phản gắt.", "Neutral dark gray with cobalt accents.", "落ち着いたニュートラルダーク。");
    public static string ThemeWhite => T("极简纯白 (White)", "White", "White", "ホワイト");
    public static string ThemeWhiteHelp => T("简约中性浅色主题。", "Nền trắng tối giản trung tính.", "Clean neutral light theme.", "シンプルなライトテーマ。");
    public static string ThemeSystem => T("跟随系统", "Theo hệ thống", "System", "システム設定");
    public static string ThemeSystemHelp => T("自动跟随手机/系统的深色或浅色模式。", "Tự động đổi sáng/tối theo hệ thống.", "Follows your OS light or dark mode.", "OSのライト/ダーク設定に連動。");

    public static string Scaling => T("画面比例", "Tỉ lệ màn hình", "Aspect scaling", "スケーリング");
    public static string ScalingHelp => T("保持游戏原始 4:3 画面比例，或拉伸铺满整个屏幕。", "Giữ đúng khung hình 4:3 hoặc kéo giãn kín cửa sổ.", "Keep original 4:3 proportions or stretch to fill.", "元の4:3比率を維持するか画面いっぱいに引き伸ばします。");
    public static string ScalingUniform => T("保持原始 4:3 比例", "Giữ đúng tỉ lệ 4:3", "Keep 4:3 aspect", "アスペクト比を維持 (4:3)");
    public static string ScalingFill => T("拉伸铺满全屏", "Kéo đầy cửa sổ", "Stretch to fill", "画面いっぱいに表示");
    public static string Filtering => T("画面缩放滤镜", "Lọc ảnh khi phóng to", "Image filtering", "拡大フィルタ");
    public static string FilteringHelp => T("平滑插值（推荐）或像素锐利模式（Nearest）。", "Mịn mượt (HighQuality) hoặc sắc nét điểm ảnh (Nearest).", "Smooth interpolation or crisp nearest-neighbor pixels.", "滑らかな補間またはドット重視のニアレストネイバー。");
    public static string FilteringSmooth => T("平滑高清 (High Quality)", "Mịn mượt (High Quality)", "Smooth (High Quality)", "滑らか (高品質)");
    public static string FilteringCrisp => T("像素锐利 (Nearest)", "Sắc nét (Nearest)", "Crisp (Nearest)", "くっきり (ニアレスト)");
    public static string StartFullscreen => T("启动游戏时自动全屏", "Vào game ở chế độ toàn màn hình", "Start games in fullscreen", "フルスクリーンで起動");
    public static string StartFullscreenHelp => T("游玩时可随时按 Alt+Enter 或 F11 切换全屏。", "Bạn luôn có thể nhấn Alt+Enter hoặc F11 để chuyển đổi.", "You can always press Alt+Enter or F11 while playing.", "プレイ中いつでも Alt+Enter / F11 で切り替え可能です。");
    public static string FrameRate => T("帧率节奏", "Tốc độ khung hình", "Frame rate", "フレームレート");
    public static string FrameRateHelp => T(
        "原版引擎以每秒 60 帧运行（省电且稳定）；选择跟随屏幕刷新率会更流畅，但会增加发热与耗电。",
        "Nhịp của game là 60 khung hình mỗi giây, đúng như engine gốc. Theo màn hình thì mượt hơn nhưng tốn CPU và pin hơn.",
        "The game's pace is 60 frames a second, as the original engine runs. The screen's rate is smoother on a fast screen but uses more processor and battery.",
        "ゲームのペースは元のエンジンと同じ毎秒60フレームです。画面に合わせると滑らかになりますが、CPUとバッテリーの消費が増えます。");
    public static string PaceGame => T("原生节奏 (60 FPS)", "Nhịp của game (60 FPS)", "Game pace (60 FPS)", "ゲームのペース (60 FPS)");
    public static string PaceDisplay => T("跟随屏幕刷新率", "Theo màn hình", "Match the screen", "画面に合わせる");
    public static string ShowFps => T("显示帧率 (FPS)", "Hiện bộ đếm FPS", "Show FPS counter", "FPSカウンターを表示");
    public static string ShowFpsHelp => T("游玩时在画面左上角显示实时帧数。", "Hiển thị số khung hình mỗi giây ở góc trên trái khi chơi.", "Displays frames per second in the top-left corner.", "プレイ中に左上にFPSを表示します。");
    public static string On => T("开启", "Bật", "On", "オン");
    public static string Off => T("关闭", "Tắt", "Off", "オフ");

    public static string SaveRoot => T("存档与配置目录", "Thư mục dữ liệu & Save", "Data & saves folder", "データ・セーブフォルダ");
    public static string OpenFolder => T("打开目录", "Mở thư mục", "Open folder", "フォルダを開く");

    // Updates & Debug
    public static string GroupOnline => T("在线更新", "Trực tuyến", "Online", "オンライン");
    public static string GroupDebug => T("日志与调试", "Gỡ lỗi", "Debug", "デバッグ");
    public static string DebugLogs => T("写入调试日志", "Ghi log gỡ lỗi", "Write debug logs", "デバッグログを書き出す");
    public static string DebugLogsHelp => T(
        "在存档目录生成 debug.log、script.log 与 perf.log（排查异常时开启，下次进入游戏生效）。",
        "debug.log, script.log và perf.log trong thư mục save của game. Áp dụng từ lần mở game sau.",
        "debug.log, script.log and perf.log in the game's save folder, for bug reports. Takes effect when a game is opened.",
        "ゲームのセーブフォルダに debug.log・script.log・perf.log を書き出します（次にゲームを開いたときから有効）。");
    public static string CheckGitHub => T("检查 GitHub 更新", "Tìm bản cập nhật trên GitHub", "Look for updates on GitHub", "GitHubで更新を確認");
    public static string CheckGitHubHelp => T("关闭后应用完全离线运行。", "Tắt: không kết nối mạng.", "Off: does not go online.", "オフ：ネットに接続しません。");
    public static string UpdateTitle => T("发现新版本 {0}", "Đã có OpenNeXAS {0}", "OpenNeXAS {0} is out", "OpenNeXAS {0} が公開されました");
    public static string UpdateYouHave => T("当前版本为 {0}，更新内容：", "Bạn đang dùng {0}. Những gì thay đổi:", "You have {0}. What changed:", "現在のバージョンは {0} です。変更点：");
    public static string UpdateNow => T("立即更新 ({0})", "Cập nhật ({0})", "Update ({0})", "更新 ({0})");
    public static string UpdateLater => T("稍后再说", "Để sau", "Later", "後で");
    public static string UpdateSkip => T("跳过此版本", "Bỏ qua bản này", "Skip this version", "このバージョンをスキップ");
    public static string UpdateDownloading => T("正在下载… {0} / {1}", "Đang tải… {0} / {1}", "Downloading… {0} of {1}", "ダウンロード中… {0} / {1}");
    public static string UpdateFailed => T("更新失败：{0}", "Cập nhật không được: {0}", "The update stopped: {0}", "更新できませんでした：{0}");
    public static string UpdateByHand => T("请手动下载新版本安装包。", "Hãy tải bản mới từ trang release.", "Download the new version manually.", "リリースページから新しいバージョンをダウンロードしてください。");
    public static string UpdateAllowInstall => T("请先允许安装未知来源应用，然后再次点击更新。", "Hãy cho phép cài ứng dụng ở trang vừa mở.", "Allow installing apps in the opened settings page.", "アプリのインストールを許可してから再度お試しください。");

    public static IReadOnlyList<(string Key, string Desc)> Shortcuts =>
    [
        (T("左键 / Enter / 空格 / Z", "Click / Enter / Space / Z", "Click / Enter / Space / Z", "クリック / Enter / Space / Z"), T("推进对话 / 确认选择", "Tiếp tục hội thoại / chọn mục", "Advance text / confirm", "テキスト送り / 決定")),
        (T("右键 / Esc / X", "Chuột phải / Esc / X", "Right click / Esc / X", "右クリック / Esc / X"), T("隐藏文本框 / 返回上一级", "Ẩn hộp thoại / quay lại", "Hide the text box / back", "ウィンドウ消去 / 戻る")),
        (T("鼠标滚轮向上", "Lăn chuột lên", "Wheel up", "ホイール上"), T("打开对话历史记录 (Backlog)", "Mở nhật ký thoại (Backlog)", "Open the text backlog", "バックログを開く")),
        (T("按住 Ctrl", "Giữ Ctrl", "Hold Ctrl", "Ctrl 長押し"), T("按住期间快进已读文本", "Tua nhanh đoạn đã đọc", "Skip read text while held", "押している間 既読スキップ")),
        ("F1", T("紧急隐藏画面 (老板键)", "Ẩn màn hình (Panic)", "Panic screen", "パニック画面")),
        ("F2", T("切换快进模式", "Bật/tắt tua nhanh", "Skip on / off", "スキップ切り替え")),
        ("F3", T("截取游戏画面 (ScreenShot 目录)", "Chụp màn hình", "Screenshot (ScreenShot folder)", "画面保存（ScreenShotフォルダ）")),
        ("F5 / F6 / F7", T("打开游戏内 存档 / 读档 / 系统设置", "Màn Lưu / Tải / Cấu hình của game", "The game's Save / Load / Config", "セーブ / ロード / コンフィグ")),
        ("Alt+Enter / F11 / F4", T("切换全屏 / 窗口模式", "Chuyển toàn màn hình / cửa sổ", "Toggle fullscreen", "フルスクリーン切り替え")),
        (T("关闭窗口 (×)", "Đóng cửa sổ (×)", "Close the window (×)", "ウィンドウを閉じる（×）"), T("返回启动页（再次关闭则退出应用）", "Quay về màn chính", "Back to home (close again to quit)", "ホームに戻る（もう一度閉じると終了）")),
    ];

    // Touch side bar & touch help
    public static string TouchMenu => T("菜单", "Menu", "Menu", "メニュー");
    public static string TouchAuto => T("自动", "Auto", "Auto", "オート");
    public static string TouchSkip => T("快进", "Skip", "Skip", "スキップ");
    public static string TouchLog => T("回看", "Log", "Log", "ログ");
    public static string TouchExit => T("退出", "Thoát", "Exit", "終了");
    public static string TouchExitAgain => T("确认?", "Thoát?", "Exit?", "終了?");
    public static string GroupTouch => T("手机触控操作指南", "Điều khiển cảm ứng", "Touch controls", "タッチ操作");
    public static IReadOnlyList<(string Key, string Desc)> TouchControls =>
    [
        (T("轻点屏幕", "Chạm", "Tap", "タップ"), T("推进对话 / 确认点击按钮与选项", "Tiếp tục hội thoại / chọn mục", "Advance text / confirm", "テキスト送り / 決定")),
        (T("长按 / 拖动", "Giữ / kéo", "Hold / drag", "長押し / ドラッグ"), T("模拟按住左键，用于拖动音量滑块与滚动条", "Giữ chuột trái / kéo thanh trượt", "Hold the left button / drag sliders and scroll bars", "左ボタンを押し続ける / スライダー・スクロールバーを動かす")),
        (T("双指上下滑动", "Vuốt 2 ngón lên/xuống", "Two fingers up / down", "2本指で上下"), T("模拟滚轮：打开并上下滚动对话历史记录", "Mở và cuộn nhật ký thoại", "As the wheel: open and scroll the backlog", "ホイールと同じ：バックログを開く・スクロール")),
        (T("菜单", "Menu", "Menu", "メニュー"), T("第1次：控制栏（存档/读档/设置…）；第2次：系统栏（回标题/退出）；第3次：收起；系统界面内相当于返回",
            "Lần 1: thanh điều khiển, lần 2: thanh hệ thống, lần 3: đóng; trong màn hệ thống: quay lại",
            "1st: control bar (Save / Load / Config…), 2nd: system bar (Title / Exit), 3rd: close; in system screen: back",
            "1回目：コントロールバー、2回目：システムバー、3回目：閉じる；システム画面では戻る")),
        (T("系统返回键", "Nút Back", "Back", "戻る"), T("模拟鼠标右键：隐藏文本框 / 返回上一级", "Như chuột phải: ẩn hộp thoại / quay lại", "As a right click: hide the text box / back", "右クリックと同じ：ウィンドウ消去 / 戻る")),
        (T("自动", "Auto", "Auto", "オート"), T("开启或关闭自动播放对话", "Bật/tắt tự động chạy chữ", "Auto mode on / off", "オートモード切り替え")),
        (T("快进", "Skip", "Skip", "スキップ"), T("按住快进已读对话", "Giữ để tua nhanh đoạn đã đọc", "Hold to skip read text", "押している間 既読スキップ")),
        (T("回看", "Log", "Log", "ログ"), T("打开或关闭历史对话记录", "Mở / đóng nhật ký thoại", "Open / close the text backlog", "バックログを開く / 閉じる")),
        (T("退出", "Thoát", "Exit", "終了"), T("连点两次返回主页（保存进度并可进入基础设置）", "Chạm hai lần để quay về trang chính", "Tap twice to return to home", "2回タップでホームに戻る")),
        ("› / ‹", T("折叠或展开右侧触控栏", "Thu gọn / mở thanh nút", "Fold / unfold the bar", "バーをたたむ / 開く")),
    ];
}
