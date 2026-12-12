// ------------------------------------------------------------------------------------------------
// impex.inc - share characters (owner 12-11: "can you also add import and export of custom NPCs/Moddmee characters?").
//
// Export: a saved character of Lucia's or Jason's ('Saved characters' page: "Enter on a character - Exports it to
// share"), or a person of the world as saved ("Export <them> to share"), becomes ONE text file in
// Documents\Modmee\Characters\<name>.txt: a header (impex_fmt.h: "modmee character 1", kind, whose, sex, name, the game
// model) and the very lines the editor keeps for it (cc_save_to / pe_save's file; a person also carries the record of
// the person whose look they wear, so the file works in a game that never read them).
// Import: the same page lists that folder's files as cards. Enter on one:
//   - Lucia's or Jason's page: a saved character becomes a new saved character of the one in the editor (40 at most);
//     a person of the world goes back on everyone of that model in the world (their old file is kept in
//     modmee_saved\removed first).
//   - a person's page: either kind goes onto the person in the editor (pe_put_saved: the same rules as a saved
//     character - a woman's goes on women, a man's on men; Save keeps it).
// A file is never trusted: impex_fmt.h reads only the lines the editor writes (numbers, names of people and sliders),
// a piece this game does not have is left out and named in the log, a bad, foreign or newer file is refused with the
// reason on its card. Only regular .txt files of that folder are read (a link out of it is refused: the opened file's
// real path must be in the folder). Everything that goes on still goes through the editor's own checks (adults only,
// the body rules for the other sex: cc_slot_load, pe_put_saved, person_load).
// ------------------------------------------------------------------------------------------------
// (impex_fmt.h, <shlobj.h>, <shellapi.h> and <thread> are included at the top of plugin.cpp: this file sits inside its namespace)
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")

std::string ix_u8(const std::wstring& w)
{
    if (w.empty())
        return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<size_t>(std::max(n, 0)), '\0');
    if (n > 0)
        WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}
std::wstring ix_w(const std::string& s)  // (the names made here are ASCII: impex_fmt.h's clean_name)
{
    return std::wstring(s.begin(), s.end());
}
// Documents\Modmee\Characters (made when missing); without a Documents folder: modmee_characters next to the mod
std::filesystem::path ix_dir()
{
    static std::filesystem::path d;
    if (d.empty()) {
        PWSTR p = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &p)) && p && *p)
            d = std::filesystem::path(p) / L"Modmee" / L"Characters";
        if (p)
            CoTaskMemFree(p);
        if (d.empty())
            d = g_dir / L"modmee_characters";
        std::error_code ec;
        std::filesystem::create_directories(d, ec);  // (once: the page asks for the folder every frame)
        logf("impex: shared characters live in %ls%s", d.c_str(), ec ? " (could not be made)" : "");
    }
    return d;
}
std::string ix_dir_text()
{
    static std::string t;
    if (t.empty())
        t = ix_u8(ix_dir().wstring());
    return t;
}
#include "impex_known.h"
// r301: a piece this game has - the built-in tables (impex_known.h: catalog, all people's pieces, the game's piece
// tables; a child's piece never), then what the game has loaded (its places, the catalog kits' parts, the people's
// pieces on offer), then the game itself: the piece put into an empty test outfit (taken = the game has it). The test is
// made once per piece (kept), at most g_ix_probe_left new tests per file read (a file of thousands of made-up pieces
// cannot hold the frame); none left, or no free outfit just now: left out like an unknown piece (named in the log).
std::unordered_map<uint32_t, bool> g_ix_probe;
int g_ix_probe_left = 64, g_ix_probe_asked = 0;
bool ix_known(uint32_t h)
{
    const int t = ix_table_piece(h);
    if (t < 0)
        return false;
    if (t > 0 || h == WD_LUCIA_HAIR || wd_find(h) || wd_slot(h) || wd_extra(h) || g_wd_item_piece.count(h))
        return true;
    if (const auto it = g_ix_probe.find(h); it != g_ix_probe.end())
        return it->second;
    if (g_ix_probe_left <= 0 || g_ix_probe.size() >= 8192)
        return false;
    const uint32_t c = coll_new();
    if (!coll_valid(c))
        return false;
    --g_ix_probe_left, ++g_ix_probe_asked;
    const bool ok = coll_insert(c, h, WD_BASE) || coll_insert(c, h, 0);
    coll_release(c);
    g_ix_probe[h] = ok;
    return ok;
}
std::string ix_piece_name(uint32_t h)
{
    if (const wd::Piece* p = wd_find(h))
        return wd_label(*p);
    if (const WdExtra* x = wd_extra(h))
        return x->label;
    return {};
}
std::vector<std::string> ix_lines_of(const std::filesystem::path& f)  // a file of the editor's: its lines, without comments
{
    std::vector<std::string> v;
    if (FILE* fp = _wfopen(f.c_str(), L"rb")) {
        char line[1200];
        while (fgets(line, sizeof line, fp) && v.size() < 6000) {
            std::string l = ix::trim(line);
            if (l.empty() || l[0] == '#')
                continue;
            if (l == "look *mandy")  // a character saved by a version before 0.22.5
                l = "look cs_mandy";
            v.push_back(std::move(l));
        }
        fclose(fp);
    }
    return v;
}
// the names of the pieces in the wardrobe lines (so a game without one of them can say which)
std::map<uint32_t, std::string> ix_names_of(const std::vector<std::string>& body)
{
    std::map<uint32_t, std::string> names;
    for (const std::string& l : body) {
        const char* p = l.c_str();
        if (*p == 'x')
            ++p;
        if (strncmp(p, "wear", 4))
            continue;
        p = strchr(p, ' ');
        if (!p)
            continue;
        char* e = nullptr;
        strtol(p, &e, 10);
        for (p = e; p && *p;) {
            while (*p == ' ')
                ++p;
            const unsigned long h = strtoul(p, &e, 16);
            if (e == p)
                break;
            p = e;
            if (*p == ':')
                strtoul(p + 1, &e, 16), p = e;
            if (h && !names.count(static_cast<uint32_t>(h)))
                if (std::string n = ix_piece_name(static_cast<uint32_t>(h)); !n.empty())
                    names[static_cast<uint32_t>(h)] = n;
        }
    }
    return names;
}
// one new file in the folder: <name>.txt, or <name> (2).txt ... when taken; written whole, then put in place
bool ix_write_new(const ix::Head& h, const std::vector<std::string>& body, const std::vector<std::string>& rec, const std::string& prefix, std::filesystem::path& out)
{
    const std::filesystem::path dir = ix_dir();
    {
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
    }
    std::string text = ix::write(h, body, ix_names_of(body), rec), crlf;
    crlf.reserve(text.size() + body.size() + 16);
    for (char c : text)
        crlf += c == '\n' ? std::string("\r\n") : std::string(1, c);
    const std::string base = ix::clean_name(prefix + h.name);
    for (int i = 1; i < 100; ++i) {
        const std::filesystem::path f = dir / ix_w(base + (i > 1 ? " (" + std::to_string(i) + ")" : std::string()) + ".txt");
        std::error_code ec;
        if (std::filesystem::exists(f, ec))
            continue;
        const std::filesystem::path tmp = dir / L"modmee_export.part";
        FILE* fp = _wfopen(tmp.c_str(), L"wb");
        if (!fp)
            return false;
        const bool ok = fwrite(crlf.data(), 1, crlf.size(), fp) == crlf.size();
        if (fclose(fp) != 0 || !ok) {
            DeleteFileW(tmp.c_str());
            return false;
        }
        if (MoveFileExW(tmp.c_str(), f.c_str(), MOVEFILE_WRITE_THROUGH)) {
            out = f;
            return true;
        }
        DeleteFileW(tmp.c_str());
    }
    return false;
}
// what a person is to the cards: 1 a woman, 2 a man, 0 not known
int ix_sex_of_model(uint64_t m)
{
    const auto& hashes = cc_people_hashes();
    for (size_t i = 0; i < g_people.size() && i < hashes.size(); ++i)
        if (hashes[i] == m)
            return cc_sex(g_people[i].first, cc_tag(g_people[i].first));
    return 0;
}
std::string ix_name_of_model(uint64_t m)  // the people list's key of a model ("" not on it)
{
    const auto& hashes = cc_people_hashes();
    for (size_t i = 0; i < g_people.size() && i < hashes.size(); ++i)
        if (hashes[i] == m)
            return g_people[i].first;
    return {};
}

// ---- Export
bool g_ix_export = false;  // Lucia's / Jason's page: Enter on a saved character exports it (instead of putting it on)
double g_ix_rows_at = -1e9;
bool ix_export_slot(int n, std::filesystem::path* out_path = nullptr, const std::string& prefix = {})
{
    const std::filesystem::path src = cc_slot_file(n);
    std::error_code ec;
    if (!std::filesystem::exists(src, ec)) {
        g_cc_note = "Character " + std::to_string(n) + " is gone.";
        return false;
    }
    const std::vector<std::string> body = ix_lines_of(src);
    if (g_people.empty())
        people_load();
    std::string look, label;
    for (const std::string& l : body)
        if (l.rfind("look ", 0) == 0)
            look = ix::trim(l.substr(5));
    cc_slots_scan();
    for (const CcSlot& s : g_cc_slots)
        if (s.n == n)
            label = s.label;
    const bool jason = g_cc_who == PERSCHAR_JASON;
    ix::Head h;
    h.version = ix::VERSION;
    h.kind = "saved";
    h.who = jason ? "jason" : "lucia";
    h.model = !look.empty() && look != "?" ? vise::game::model_hash64(look.c_str()) : 0;
    int sex = h.model ? ix_sex_of_model(h.model) : 0;
    if (!sex)
        sex = jason ? 2 : 1;
    h.sex = sex == 2 ? "male" : "female";
    h.name = std::string(jason ? "Jason" : "Lucia") + " " + std::to_string(n) + (label.empty() ? std::string() : " - " + label);
    std::filesystem::path out;
    if (!ix_write_new(h, body, {}, prefix, out)) {
        g_cc_note = "Character " + std::to_string(n) + " could not be written to " + ix_dir_text() + ".";
        logf("impex: export of character %d failed (folder %ls)", n, ix_dir().c_str());
        return false;
    }
    if (out_path)
        *out_path = out;
    g_cc_note = "Exported: " + ix_u8(out.wstring()) + " - send that file. 'Open the folder' below shows it.";
    logf("impex: %s's character %d exported to %ls (%zu lines, look '%s')", jason ? "Jason" : "Lucia", n, out.c_str(), body.size(), look.c_str());
    return true;
}
// a person of the world as saved (modmee_npc_<model>.txt), with the record of the person whose look they wear
bool ix_export_person(uint64_t model, std::filesystem::path* out_path = nullptr, const std::string& prefix = {})
{
    const std::filesystem::path src = npc_file(model);
    std::error_code ec;
    if (!model || !std::filesystem::exists(src, ec)) {
        g_cc_note = "Nothing saved for this person yet: press Save first - the file is made from what is saved.";
        return false;
    }
    const std::vector<std::string> body = ix_lines_of(src);
    std::string label;
    unsigned long long look = 0;
    for (const std::string& l : body) {
        if (l.rfind("label ", 0) == 0)
            label = ix::trim(l.substr(6));
        else
            sscanf(l.c_str(), "look %llx", &look);
    }
    std::vector<std::string> rec;
    if (look) {
        PersonRead r;
        std::string why;
        if (person_load(look, r, &why)) {
            char b[96];
            snprintf(b, sizeof b, "person %016llx %.6f %.6f", static_cast<unsigned long long>(r.model), r.stature, r.frame);
            rec.push_back(b);
            for (const auto& i : r.items)
                snprintf(b, sizeof b, "item %08x %08x", i.h, i.v), rec.push_back(b);
            for (const auto& [id, v] : r.dofs)
                snprintf(b, sizeof b, "dof %08x %.6f", id, v), rec.push_back(b);
            if (r.sure)
                rec.push_back("sure 1");
        } else
            logf("impex: export of model %016llx - the record of the look's person %016llx is not there (%s): a game that never read them gets the body only",
                 static_cast<unsigned long long>(model), look, why.empty() ? "missing" : why.c_str());
    }
    if (g_people.empty())
        people_load();
    ix::Head h;
    h.version = ix::VERSION;
    h.kind = "person";
    const int sex = g_pe.on && g_pe.model == model && g_pe.sex ? g_pe.sex : ix_sex_of_model(model);
    h.sex = sex == 2 ? "male" : sex == 1 ? "female" : "";
    h.name = label.empty() ? "A person" : label;
    h.model = model;
    std::filesystem::path out;
    if (!ix_write_new(h, body, rec, prefix, out)) {
        g_cc_note = h.name + " could not be written to " + ix_dir_text() + ".";
        logf("impex: export of model %016llx failed (folder %ls)", static_cast<unsigned long long>(model), ix_dir().c_str());
        return false;
    }
    if (out_path)
        *out_path = out;
    g_cc_note = "Exported: " + ix_u8(out.wstring()) + " - send that file. 'Open the folder' below shows it.";
    logf("impex: person %s (model %016llx) exported to %ls (%zu lines, look %016llx, %zu record lines)", h.name.c_str(), static_cast<unsigned long long>(model), out.c_str(),
         body.size(), look, rec.size());
    return true;
}

// ---- The folder's files
struct IxCard {
    std::wstring file;
    uint64_t size = 0, mtime = 0;
    bool ok = false;
    ix::Head h;
    std::string why;
};
std::vector<IxCard> g_ix_cards;
double g_ix_cards_at = -1e9;
std::string g_ix_folder_bad;  // the folder itself is a link: nothing is read
// the real path of an open file or folder (links resolved), lower case
std::wstring ix_final(HANDLE h)
{
    wchar_t b[1024];
    const DWORD n = GetFinalPathNameByHandleW(h, b, 1024, FILE_NAME_NORMALIZED);
    if (!n || n >= 1024)
        return {};
    std::wstring s(b, n);
    for (wchar_t& c : s)
        c = static_cast<wchar_t>(towlower(c));
    return s;
}
// a file of the folder, read whole: only a regular file whose real path is in the folder, 512 KB at most
bool ix_read(const std::wstring& name, std::string& text, std::string& why)
{
    if (name.empty() || name.find_first_of(L"\\/:") != std::wstring::npos || name == L"." || name == L"..")
        return why = "not a file of the folder", false;
    const std::filesystem::path dir = ix_dir();
    const HANDLE hd = CreateFileW(dir.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (hd == INVALID_HANDLE_VALUE)
        return why = "the folder cannot be opened", false;
    const std::wstring real_dir = ix_final(hd);
    CloseHandle(hd);
    const HANDLE h = CreateFileW((dir / name).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return why = "cannot be opened", false;
    bool ok = false;
    BY_HANDLE_FILE_INFORMATION fi{};
    const std::wstring real = ix_final(h);
    const size_t cut = real.find_last_of(L'\\');
    if (real_dir.empty() || cut == std::wstring::npos || real.substr(0, cut) != real_dir)
        why = "a link to a file outside the folder - not read";
    else if (!GetFileInformationByHandle(h, &fi) || (fi.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
        why = "not a file";
    else if (fi.nFileSizeHigh || fi.nFileSizeLow > ix::MAX_BYTES)
        why = "too big to be a character file";
    else {
        text.assign(fi.nFileSizeLow, '\0');
        DWORD got = 0;
        ok = fi.nFileSizeLow == 0 || (ReadFile(h, text.data(), fi.nFileSizeLow, &got, nullptr) && got == fi.nFileSizeLow);
        if (!ok)
            why = "could not be read";
    }
    CloseHandle(h);
    return ok;
}
bool ix_load(const std::wstring& name, ix::File& f, std::string& why)
{
    std::string text;
    if (!ix_read(name, text, why))
        return false;
    g_ix_probe_left = 64, g_ix_probe_asked = 0;
    if (!ix::parse(text, f, ix_known))
        return why = f.why, false;
    if (g_ix_probe_asked)
        logf("impex: %ls - %d piece%s in no table asked of the game (%zu known that way so far)", name.c_str(), g_ix_probe_asked, g_ix_probe_asked == 1 ? "" : "s",
             static_cast<size_t>(std::count_if(g_ix_probe.begin(), g_ix_probe.end(), [](const auto& e) { return e.second; })));
    return true;
}
void ix_scan()
{
    g_ix_cards_at = g_now;
    const std::filesystem::path dir = ix_dir();
    {
        std::error_code ec;  // (removed while the game runs: made again)
        if (!std::filesystem::exists(dir, ec))
            std::filesystem::create_directories(dir, ec);
    }
    g_ix_folder_bad.clear();
    const DWORD da = GetFileAttributesW(dir.c_str());
    if (da != INVALID_FILE_ATTRIBUTES && (da & FILE_ATTRIBUTE_REPARSE_POINT)) {
        WIN32_FIND_DATAW fd{};  // (a cloud folder is fine; a link or junction to somewhere else is not)
        const HANDLE fh = FindFirstFileW(dir.c_str(), &fd);
        if (fh != INVALID_HANDLE_VALUE) {
            FindClose(fh);
            if (fd.dwReserved0 == IO_REPARSE_TAG_SYMLINK || fd.dwReserved0 == IO_REPARSE_TAG_MOUNT_POINT)
                g_ix_folder_bad = "The Characters folder is a link to somewhere else: Modmee reads only a real folder there.";
        }
    }
    std::vector<IxCard> now;
    if (g_ix_folder_bad.empty()) {
        std::error_code ec;
        for (auto it = std::filesystem::directory_iterator(dir, ec); !ec && it != std::filesystem::directory_iterator() && now.size() < 200; it.increment(ec)) {
            const std::wstring name = it->path().filename().wstring();
            std::wstring ext = it->path().extension().wstring();
            for (wchar_t& c : ext)
                c = static_cast<wchar_t>(towlower(c));
            std::error_code e2;
            if (ext != L".txt" || it->is_directory(e2))
                continue;
            IxCard c;
            c.file = name;
            c.size = it->file_size(e2);
            c.mtime = static_cast<uint64_t>(it->last_write_time(e2).time_since_epoch().count());
            const IxCard* was = nullptr;
            for (const IxCard& o : g_ix_cards)
                if (o.file == name && o.size == c.size && o.mtime == c.mtime)
                    was = &o;
            if (was)
                c = *was;
            else {
                ix::File f;
                c.ok = ix_load(name, f, c.why);
                c.h = f.h;
                if (c.why.size() > 70)
                    c.why.resize(70);
            }
            now.push_back(std::move(c));
        }
    }
    std::sort(now.begin(), now.end(), [](const IxCard& a, const IxCard& b) { return a.file < b.file; });
    g_ix_cards = std::move(now);
}

// ---- Import
void ix_log_read(const std::wstring& name, const ix::File& f)
{
    if (f.skipped.empty() && !f.dropped)
        return;
    std::string list;
    for (size_t i = 0; i < f.skipped.size() && i < 20; ++i)
        list += (i ? ", " : "") + f.skipped[i];
    if (f.skipped.size() > 20)
        list += " and " + std::to_string(f.skipped.size() - 20) + " more";
    logf("impex: %ls - %zu piece%s this game does not have left out%s%s; %d line%s not read (not what the editor writes, or nothing left of them)", name.c_str(),
         f.skipped.size(), f.skipped.size() == 1 ? "" : "s", f.skipped.empty() ? "" : ": ", list.c_str(), f.dropped, f.dropped == 1 ? "" : "s");
}
std::string ix_read_note(const ix::File& f)
{
    if (f.skipped.empty())
        return {};
    return " " + std::to_string(f.skipped.size()) + " piece" + (f.skipped.size() == 1 ? "" : "s") + " this game does not have " +
           (f.skipped.size() == 1 ? "was" : "were") + " left out (named in modmee.log).";
}
// a saved character's lines as the one in the editor keeps them: a file made for the other one (Jason's for Lucia and
// back) has its two wardrobes the other way round (wear: their own body's set, xwear: the other sex's)
std::vector<std::string> ix_saved_lines(const ix::File& f, bool for_jason)
{
    const bool swap = (f.h.who == "jason") != for_jason;
    std::vector<std::string> v;
    for (const std::string& l : f.body) {
        if (swap && l.rfind("xwear", 0) == 0)
            v.push_back(l.substr(1));
        else if (swap && l.rfind("wear", 0) == 0)
            v.push_back("x" + l);
        else
            v.push_back(l);
    }
    return v;
}
bool ix_put_file(const std::filesystem::path& to, const std::string& comment, const std::vector<std::string>& lines, bool replace)
{
    const std::filesystem::path tmp = g_dir / L"modmee_import.tmp";
    FILE* fp = _wfopen(tmp.c_str(), L"wb");
    if (!fp)
        return false;
    fprintf(fp, "# %s\n", ix::clean_text(comment, 200).c_str());
    for (const std::string& l : lines)
        fprintf(fp, "%s\n", l.c_str());
    if (fclose(fp) != 0 || !MoveFileExW(tmp.c_str(), to.c_str(), replace ? MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH : MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tmp.c_str());
        return false;
    }
    return true;
}
// a saved character from a file: the next free place of the one in the editor (0: none, why in g_cc_note)
int ix_add_slot(const ix::File& f)
{
    std::error_code ec;
    std::filesystem::create_directories(g_dir / L"modmee_saved", ec);
    int n = 1;
    while (n <= 40 && std::filesystem::exists(cc_slot_file(n), ec))
        ++n;
    const bool jason = g_cc_who == PERSCHAR_JASON;
    if (n > 40) {
        g_cc_note = std::string("All 40 places of ") + (jason ? "Jason" : "Lucia") + "'s saved characters are taken: remove one first (select it, press Delete), then import again.";
        return 0;
    }
    if (!ix_put_file(cc_slot_file(n), "Modmee character: imported from a shared file (" + f.h.name + ").", ix_saved_lines(f, jason), false)) {
        g_cc_note = "The character could not be written into modmee_saved.";
        return 0;
    }
    const uint32_t key = tb_slot_key(jason, n);  // (a place used again: its old portrait goes)
    if (!g_su_thumb_dir.empty())
        DeleteFileW(tb_path(SU_TB_PORTRAIT, key).c_str());
    tb_set_have(SU_TB_PORTRAIT, key, 2);
    cc_slots_scan();
    g_pe_slots_at = -1e9;
    return n;
}
// the record of the person whose look a person wears: the game's own if it has one, else the file's - written only to
// be read back through the same adults-only check as every record (and removed again when that refuses it)
bool ix_rec_ensure(const ix::File& f, uint64_t look, std::string& why)
{
    if (!look)
        return true;
    if (model_child(look))
        return why = "adults only", false;
    PersonRead r;
    if (person_known(look))
        return person_load(look, r, &why);
    for (const std::string& l : f.rec) {
        unsigned a = 0, b = 0;
        unsigned long long m = 0;
        float x = 0, y = 0;
        if (sscanf(l.c_str(), "person %llx %f %f", &m, &x, &y) == 3)
            r.model = m, r.stature = x, r.frame = y;
        else if (sscanf(l.c_str(), "item %x %x", &a, &b) == 2 && r.items.size() < 400)
            r.items.push_back({a, b});
        else if (sscanf(l.c_str(), "dof %x %f", &a, &x) == 2 && std::isfinite(x) && r.dofs.size() < 2000)
            r.dofs.emplace_back(a, x);
        else if (l == "sure 1")
            r.sure = true;
    }
    if (r.model != look || r.items.size() < 3 || !std::isfinite(r.stature) || !std::isfinite(r.frame))
        return why = "the file has no record of the person whose look they wear", false;
    person_save(r);
    PersonRead chk;
    if (!person_load(look, chk, &why)) {
        DeleteFileW(person_file(look).c_str());
        return false;
    }
    logf("impex: the record of model %016llx came with the file (adult check passed)", static_cast<unsigned long long>(look));
    return true;
}
// a person of the world from a file: the lines their file gets (the look left out when its person cannot be used)
std::vector<std::string> ix_npc_lines(const ix::File& f, bool check_look, std::string& look_why)
{
    std::vector<std::string> v;
    for (const std::string& l : f.body) {
        unsigned long long m = 0;
        if (sscanf(l.c_str(), "look %llx", &m) == 1 && check_look && !ix_rec_ensure(f, m, look_why))
            continue;
        v.push_back(l);
    }
    return v;
}
// that model's saved change read again (as npc_load_all reads each one): everyone of it in the world gets it
void ix_npc_reload(uint64_t model)
{
    if (!g_npc_loaded) {
        npc_load_all();
        return;
    }
    g_npc_edits.erase(std::remove_if(g_npc_edits.begin(), g_npc_edits.end(), [&](const NpcEdit& x) { return x.model == model; }), g_npc_edits.end());
    NpcEdit e;
    if (!npc_read(npc_file(model), e) || e.model != model || model_child(e.model))
        return;
    if (e.look) {
        PersonRead r;
        std::string why;
        if (model_child(e.look) || !person_load(e.look, r, &why) || !r.sure || r.items.size() < 3) {
            logf("impex: model %016llx - the look of model %016llx is not used (%s)", static_cast<unsigned long long>(model), static_cast<unsigned long long>(e.look),
                 why.empty() ? "their record is missing" : why.c_str());
            e.look = 0;
        } else {
            e.look_items = r.items, e.look_dofs = r.dofs;
            npc_look_split(e);
        }
    }
    if (!e.ctl.empty() || e.size > 0 || e.look || !e.wear.empty()) {
        e.gen = ++g_npc_gen;
        g_npc_edits.push_back(e);
    }
}
void ix_restore_npc(const ix::File& f, const std::wstring& name)
{
    const uint64_t model = f.h.model;
    if (model_child(model)) {
        g_cc_note = "That file is of a person who cannot be edited: adults only.";
        return;
    }
    std::string look_why;
    const std::vector<std::string> lines = ix_npc_lines(f, true, look_why);
    if (!look_why.empty())
        logf("impex: %ls - the look they wore is left out (%s)", name.c_str(), look_why.c_str());
    std::error_code ec;
    const std::filesystem::path file = npc_file(model);
    if (std::filesystem::exists(file, ec)) {  // their change as it was: kept, as a removed saved character is
        const std::filesystem::path bin = g_dir / L"modmee_saved" / L"removed";
        std::filesystem::create_directories(bin, ec);
        SYSTEMTIME t{};
        GetLocalTime(&t);
        wchar_t stamp[40];
        swprintf(stamp, 40, L"%04u%02u%02u-%02u%02u%02u-", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
        ec.clear();
        std::filesystem::copy_file(file, bin / (std::wstring(stamp) + file.filename().wstring()), std::filesystem::copy_options::overwrite_existing, ec);
        if (ec) {
            g_cc_note = "Their change now could not be kept aside: nothing imported.";
            return;
        }
    }
    if (!ix_put_file(file, "Modmee person edit: imported from a shared file (" + f.h.name + ").", lines, true)) {
        g_cc_note = "The file for " + f.h.name + " could not be written: nothing imported.";
        return;
    }
    ix_npc_reload(model);
    std::string label = f.h.name;
    for (const std::string& l : lines)
        if (l.rfind("label ", 0) == 0)
            label = l.substr(6);
    g_cc_note = label + ": every " + label + " in the world gets it." + (look_why.empty() ? "" : " (The look they wore is not used: " + look_why + ".)") + ix_read_note(f);
    logf("impex: %ls - %s back on model %016llx (%zu lines; a change they had before is kept in modmee_saved\\removed)", name.c_str(), label.c_str(),
         static_cast<unsigned long long>(model), lines.size());
}
// either kind onto the person in the editor, through the saved characters' own way (pe_put_saved)
void ix_put_on_person(const ix::File& f, const std::wstring& name)
{
    std::vector<std::string> lines;
    uint32_t who = 0;
    std::string look;
    if (f.h.kind == "saved") {
        lines = f.body;  // (pe_put_saved takes the right wardrobe by the 'who' below)
        who = f.h.who == "jason" ? PERSCHAR_JASON : PERSCHAR_LUCIA;
        for (const std::string& l : lines)
            if (l.rfind("look ", 0) == 0)
                look = l.substr(5);
    } else {
        unsigned long long lm = 0;
        for (const std::string& l : f.body)
            sscanf(l.c_str(), "look %llx", &lm);
        std::string why;
        if (lm && !ix_rec_ensure(f, lm, why)) {
            logf("impex: %ls - the look they wore is left out (%s)", name.c_str(), why.c_str());
            lm = 0;
        }
        look = ix_name_of_model(lm ? lm : f.h.model);
        if (!look.empty())
            lines.push_back("look " + look);
        for (const std::string& l : f.body) {
            unsigned id = 0;
            float v = 0;
            if (sscanf(l.c_str(), "ctl %x %f", &id, &v) == 2) {
                char b[40];
                snprintf(b, sizeof b, "c %08x %.6f", id, v);
                lines.push_back(b);
            } else if (l.rfind("size ", 0) == 0 || l.rfind("skin ", 0) == 0 || l.rfind("wear", 0) == 0)
                lines.push_back(l);
        }
        who = f.h.sex == "male" ? PERSCHAR_JASON : f.h.sex == "female" ? PERSCHAR_LUCIA : 0;
    }
    const std::filesystem::path tmp = g_dir / L"modmee_import_on.tmp";
    if (!ix_put_file(tmp, "Modmee: a shared character being put on", lines, true)) {
        g_cc_note = "The character could not be read in: nothing changed.";
        return;
    }
    PeSlot ps;
    ps.file = tmp, ps.label = f.h.name, ps.look = look, ps.who = who;
    g_pe_slots.push_back(ps);
    const std::string before = g_cc_note;
    pe_put_saved(static_cast<int>(g_pe_slots.size()) - 1);
    g_pe_slots.erase(std::remove_if(g_pe_slots.begin(), g_pe_slots.end(), [&](const PeSlot& x) { return x.file == tmp; }), g_pe_slots.end());
    DeleteFileW(tmp.c_str());
    if (g_cc_note != before)
        g_cc_note += ix_read_note(f);
    logf("impex: %ls (%s) put on %s", name.c_str(), f.h.kind.c_str(), g_pe.label.c_str());
}
void ix_import(int idx, const std::string& text)
{
    if (idx < 0 || idx >= static_cast<int>(g_ix_cards.size()) || g_ix_cards[idx].h.name != text) {  // (the list changed: find it by name)
        idx = -1;
        for (size_t i = 0; i < g_ix_cards.size(); ++i)
            if (g_ix_cards[i].h.name == text || ix_u8(g_ix_cards[i].file) == text)
                idx = static_cast<int>(i);
        if (idx < 0) {
            g_cc_note = "That file is gone from the folder.";
            return;
        }
    }
    const std::wstring name = g_ix_cards[idx].file;
    if (!g_wd_slots_done) {
        g_cc_note = "Still reading the game's wardrobe: import again in a moment.";
        return;
    }
    ix::File f;
    std::string why;
    if (!ix_load(name, f, why)) {
        g_cc_note = ix_u8(name) + " cannot be imported: " + why + ".";
        logf("impex: %ls not imported - %s", name.c_str(), why.c_str());
        g_ix_cards_at = -1e9;
        return;
    }
    ix_log_read(name, f);
    if (g_pe.on) {
        ix_put_on_person(f, name);
        return;
    }
    if (f.h.kind == "person") {
        ix_restore_npc(f, name);
        return;
    }
    if (const int n = ix_add_slot(f)) {
        const std::string whose = g_cc_who == PERSCHAR_JASON ? "Jason" : "Lucia";
        g_cc_note = f.h.name + " is " + whose + "'s character " + std::to_string(n) + " now: Enter on it puts it on." + ix_read_note(f);
        logf("impex: %ls imported as %s's character %d (%zu lines, made for %s)", name.c_str(), whose.c_str(), n, f.body.size(), f.h.who.c_str());
    }
}
void ix_open_folder()
{
    const std::wstring d = ix_dir().wstring();
    std::thread([d] {
        if (SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE))) {
            ShellExecuteW(nullptr, L"open", d.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            CoUninitialize();
        }
    }).detach();
    g_cc_note = "The folder opens in Explorer: " + ix_u8(d);
    logf("impex: folder opened (%ls)", d.c_str());
}

// ---- The page's rows (the 'Saved characters' page of Lucia, Jason or a person) and its presses
void ix_rows(CcView& v)
{
    if (g_now - g_ix_rows_at > 2.0)
        g_ix_export = false;  // (the page was left: Enter puts characters on again)
    g_ix_rows_at = g_now;
    if (g_now - g_ix_cards_at > 3.0)
        ix_scan();
    cc_row(v, 2, "Shared characters");
    if (!g_ix_folder_bad.empty()) {
        cc_row(v, 4, g_ix_folder_bad);
        return;
    }
    cc_row(v, 4, "A shared character is one .txt file in " + ix_dir_text() + ". Put a file someone sent you there and it shows up here. " +
                     (g_pe.on ? "Enter puts it on " + g_pe.label + "." : "Enter adds it to the saved characters (a person of the world goes back on everyone of them)."));
    cc_row(v, 0, "Open the folder", A_IX_OPEN, 0, "Documents\\Modmee\\Characters");
    for (size_t i = 0; i < g_ix_cards.size(); ++i) {
        const IxCard& c = g_ix_cards[i];
        std::string what;
        if (!c.ok)
            what = "not readable: " + c.why;
        else if (c.h.kind == "person")
            what = std::string("person of the world") + (c.h.sex == "female" ? ", a woman" : c.h.sex == "male" ? ", a man" : "");
        else
            what = std::string(c.h.who == "jason" ? "Jason's" : "Lucia's") + " character" + (c.h.sex == "female" ? ", a woman" : c.h.sex == "male" ? ", a man" : "");
        cc_row(v, 6, c.ok ? c.h.name : ix_u8(c.file), A_IX_FILE, static_cast<int>(i), what);
    }
    if (g_ix_cards.empty())
        cc_row(v, 4, "No shared characters in the folder yet.");
}
bool ix_press(const CcRow& r, int chip)
{
    switch (r.act) {
    case A_IX_MODE:
        g_ix_export = chip >= 0 && chip < 2 ? chip == 1 : !g_ix_export;
        g_ix_rows_at = g_now;
        g_cc_note = g_ix_export ? "Enter on a saved character now exports it: one file in " + ix_dir_text() + "." : std::string("Enter on a saved character puts it on again.");
        return true;
    case A_IX_EXPORT:
        if (!g_pe.on)
            return true;
        if (!g_pe.saved || g_pe.dirty)
            g_cc_note = "Press Save first: the file is made from what is saved of " + g_pe.label + ".";
        else
            ix_export_person(g_pe.model);
        return true;
    case A_IX_OPEN:
        ix_open_folder();
        return true;
    case A_IX_FILE:
        ix_import(r.arg, r.text);
        return true;
    case A_SLOT:
        if (g_ix_export && g_cc.page == P_SAVED && !g_pe.on) {
            ix_export_slot(r.arg);
            return true;
        }
        return false;
    default:
        return false;
    }
}

