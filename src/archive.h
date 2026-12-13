#pragma once
#include "app.h"
#include <functional>
#include <memory>

bool InitArchive();       // 7z.dll ロード
void CloseArchive();      // クリーンアップ

// 書庫ファイルの削除・改名の間、書庫を閉じて先読み等が開き直すのを止める。
// UI スレッドで、ファイル操作を囲むスコープに置く（enable=false なら何もしない）
class ArchiveSuspend
{
public:
    explicit ArchiveSuspend(bool enable);
    ~ArchiveSuspend() { Release(); }
    void Release(); // スコープ終了前に解除する
    ArchiveSuspend(const ArchiveSuspend&) = delete;
    ArchiveSuspend& operator=(const ArchiveSuspend&) = delete;
private:
    bool active_;
};

void DeleteLegacyEntryCaches(); // 旧版の書庫一覧キャッシュを裏で削除
bool IsArchiveFile(const std::wstring& path);
// 書庫エントリ参照（所有権を持つ std::wstring を使用してダングリングポインタを防止）
struct ArchiveEntryRef { std::wstring path; ULONGLONG size; };
// 書庫の中の書庫（外.zip|中.rar）も開ける。その時は一時フォルダに取り出すので時間がかかることがあり、
// cancelled が true を返したらやめる。error には、中の書庫を開けなかった理由が入る
enum class ArchiveOpenError { None, NoSpace, Encrypted, NotFound }; // NotFound（ディスクに書庫が無い）は nav.cpp が入れる
bool OpenArchiveAndGetEntries(const std::wstring& archivePath,
                              std::vector<ArchiveEntryRef>& outEntries,
                              const std::function<bool()>& cancelled = {}, ArchiveOpenError* error = nullptr);
// 待たずに開けるか（ディスクの書庫か、もう取り出してある中の書庫）。表紙のためだけに大きな書庫を取り出さないため
bool IsArchiveReady(const std::wstring& archivePath);
bool ExtractToMemory(const std::wstring& archivePath,
                     const std::wstring& entryPath,
                     std::vector<BYTE>& buffer);

// 展開の要求。foreground は表示中のページ用（先読み等より先に通し、取り消されるまで待つ）
struct ExtractOptions {
    bool foreground = false;
    int leadMs = 0;                  // この間は自分で展開せず、ExtractWindow に先を譲って届くのを待つ
    std::function<bool()> cancelled; // true を返したら不要になった（別のページへ移った等）
};
enum class ExtractStatus { Ok, Cancelled, Encrypted, Failed };

// 1ページを展開する（StreamCache にあればそれを返す）。キャッシュに入らない大きさでも out で返す
ExtractStatus ExtractPage(const std::wstring& archivePath, const std::wstring& entryPath,
                          std::shared_ptr<const std::vector<BYTE>>& out, const ExtractOptions& options);

// 複数ページを1回の走査で展開し、終わった順に StreamCache へ格納する
void ExtractBatch(const std::wstring& archivePath, const std::vector<std::wstring>& entryPaths,
                  const ExtractOptions& options);

// ソリッド書庫用: 表示中のページ target と、その先の entries を1回の走査で展開する。
// target のために優先してロックを取り、以降は先読みとして続ける（前面が別のページを待てば譲る）
void ExtractWindow(const std::wstring& archivePath, const std::wstring& target,
                   const std::vector<std::wstring>& entries, const std::function<bool()>& cancelled);

// ソリッド書庫か（開いたことのある書庫のみ。1ページずつの展開は毎回先頭からになり遅い）
bool IsSolidArchive(const std::wstring& archivePath);

// ハイブリッド展開: 小ファイル→メモリ、大ファイル→テンポラリ
// 戻り値: メモリの場合 buffer にデータ、テンポラリの場合 tempPath にファイルパス
bool ExtractSmart(const std::wstring& archivePath,
                  const std::wstring& entryPath,
                  ULONGLONG fileSize,
                  std::vector<BYTE>& buffer,
                  std::wstring& tempPath);

void CleanupTempFiles(); // テンポラリファイルの掃除

// PDF のページの一部（0〜1 の割合）を outW×outH で描き、BMP のバイト列で返す（拡大時の描き直し用）
bool RenderPdfRegion(const std::wstring& pdfPath, const std::wstring& entryPath,
                     float x, float y, float w, float h, UINT outW, UINT outH, std::vector<BYTE>& out);

// 以前の形（書庫のパス!中のパス）を今の形（|）にする。保存データとアドレスバーの入力に使う（ディスクを見る）
std::wstring UpgradeArchivePath(const std::wstring& path);

// いちばん内側の書庫と、その中のパスに分ける。ディスクのファイルが要る時は OuterArchivePath（archive_utils.h）
bool SplitArchivePath(const std::wstring& fullPath,
                      std::wstring& archivePath,
                      std::wstring& entryPath);
