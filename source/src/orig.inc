// ------------------------------------------------------------------------------------------------
// orig.inc - back to the original Lucia or Jason (issue #14 "Can't get base model (Lucia) back").
//
// What the game shows of a story character is the game's own outfit of them: the mod dresses them through the game's
// outfit routines, so a person's head, skin and body and the wardrobe picks are pieces of that outfit, and the game's
// save keeps the outfit as it is. With the mod removed such a save still shows them (a man's head on Lucia's copy in
// the pause menu; #14: "invisible skin with floating teeth": a person's body pieces without the body values the mod
// writes). "Back to the original" (the editor's first row) takes off everything the mod changed on that character and
// dresses them in one whole outfit of their own, so the outfit the game keeps - and saves - holds nothing of the mod's.
//
// Which outfit, best first:
//  1. "before": what they wore before the mod first changed them. Taken once per character (orig_watch) and only from
//     a body nothing of the mod's was ever chosen for: no character file of theirs, no person's look picked, no body
//     swap, no wardrobe piece, Lucia's own head on. Anything else is refused with a log line.
//  2. "default": what the game gives a fresh body of theirs - the editor's copy before anything of ours goes on it
//     (orig_fresh, creator.inc).
//  3. Neither known: the look machines' own way back (the clothes the game has them in, without the mod's pieces).
// Both lists are kept in modmee_original_lucia.txt / modmee_original_jason.txt (the mod's folder; delete the file to
// have them taken again).
// ------------------------------------------------------------------------------------------------
struct OrigKeep {
    bool read = false;
    std::vector<Item> before, deflt;
};
OrigKeep g_orig_l, g_orig_j;
OrigKeep* orig_slot(uint32_t who) { return who == PERSCHAR_LUCIA ? &g_orig_l : who == PERSCHAR_JASON ? &g_orig_j : nullptr; }
const char* orig_name(uint32_t who) { return who == PERSCHAR_JASON ? "Jason" : "Lucia"; }
std::filesystem::path orig_file(uint32_t who) { return g_dir / (who == PERSCHAR_JASON ? L"modmee_original_jason.txt" : L"modmee_original_lucia.txt"); }

// "before 9b098d4e:44e21c90 ..." / "default ..." - one line per list; anything else is skipped. A list of fewer than
// 5 pieces is no outfit and is not used.
std::vector<Item> orig_parse(const char* s)
{
    std::vector<Item> v;
    while (*s && v.size() < 300) {
        while (*s == ' ' || *s == '\t')
            ++s;
        unsigned h = 0, x = 0;
        int n = 0;
        if (sscanf(s, "%x:%x%n", &h, &x, &n) != 2 || n <= 0)
            break;
        if (h)
            v.push_back({h, x});
        s += n;
    }
    return v.size() >= 5 ? v : std::vector<Item>{};
}
OrigKeep& orig_read(uint32_t who)
{
    OrigKeep& k = *orig_slot(who);
    if (k.read)
        return k;
    k.read = true;
    if (FILE* f = _wfopen(orig_file(who).c_str(), L"rb")) {
        static char line[8192];
        while (fgets(line, sizeof line, f)) {
            if (!strncmp(line, "before ", 7))
                k.before = orig_parse(line + 7);
            else if (!strncmp(line, "default ", 8))
                k.deflt = orig_parse(line + 8);
        }
        fclose(f);
        logf("back to the original: %s's file read - before %zu pieces, default %zu pieces", orig_name(who), k.before.size(), k.deflt.size());
    }
    return k;
}
bool orig_write(uint32_t who)
{
    const OrigKeep& k = *orig_slot(who);
    const auto p = orig_file(who), t = std::filesystem::path(p).concat(L".tmp");
    FILE* f = _wfopen(t.c_str(), L"wb");
    if (!f)
        return false;
    fprintf(f, "# Modmee: %s as the game had them, for \"Back to the original\" (delete this file to have it taken again)\n", orig_name(who));
    const auto put = [&](const char* tag, const std::vector<Item>& v) {
        if (v.empty())
            return;
        fprintf(f, "%s", tag);
        for (const auto& i : v)
            fprintf(f, " %08x:%08x", i.h, i.v);
        fprintf(f, "\n");
    };
    put("before", k.before);
    put("default", k.deflt);
    const bool ok = fclose(f) == 0;
    std::error_code ec;
    if (ok)
        std::filesystem::rename(t, p, ec);
    return ok && !ec;
}

// Why nothing can be taken as "before" from this body now (nullptr: it can). Every reason is about the mod: a body the
// mod has ever changed may wear the mod's pieces in its outfit, also with the look off now.
const char* orig_dirty(uint32_t who, const std::vector<Item>& worn)
{
    std::error_code ec;
    if (std::filesystem::exists(cc_char_file_of(who), ec))
        return "the editor has kept changes for them (their character file is there)";
    if (g_bs_on)
        return "a body swap is on";
    if (who == PERSCHAR_LUCIA) {
        if (g_cfg.enabled || g_cfg.head_model || g_cfg.picked)
            return "a person's look is or was chosen for her";
        if (!contains(worn, g_lucia_face[0].h))
            return "her own head piece is not on her";
        for (const auto& i : worn)
            if (contains(g_src_items, i.h) && !is_wearable(i.h) && !contains(g_lucia_face, i.h) && !contains(g_lucia_ident, i.h))
                return "a piece of a person's look is on her";
    } else {
        if (std::filesystem::exists(ol_file(who), ec) || g_ol.st != OlState::Off)
            return "a person's look is or was chosen for him";
        for (const auto& i : g_ol_base_own)  // his head as the game gives it (known once the editor was open)
            if (in(zt::APPEAR, i.h) && !contains(worn, i.h))
                return "his own head pieces are not all on him";
    }
    for (const auto& i : worn)
        if (wd_main_set_piece(i.h, who))
            return "a piece of the wardrobe set is on them";
    return nullptr;
}
// "before": the played story character, calm for 3 looks in a row (2 s apart), the editor closed, no cutscene.
void orig_watch()
{
    static double next = 0;
    static std::vector<Item> last;
    static uint32_t last_who = 0;
    static int same = 0;
    static std::string said[2];
    if (g_now < next)
        return;
    next = g_now + 2.0;
    const uint32_t who = g_who_played;
    if ((who != PERSCHAR_LUCIA && who != PERSCHAR_JASON) || g_subj.on || g_cc.open || !who_fresh())
        return;
    OrigKeep& k = orig_read(who);
    if (!k.before.empty())
        return;
    {
        vise::NativeCall nc{};
        if (call(0x5729033625EDA6F2ULL, nc) && nc.return_bool())  // _IS_CUTSCENE_PLAYING: dressed for the cut
            return;
    }
    const uintptr_t mine = real_player_ptr();
    const auto me = real_player_ped();
    const uint64_t m = mine ? sk_model_of(mine) : 0;
    if (!me.valid() || (who == PERSCHAR_LUCIA ? m != 0x6B13B6B43F959856ull && m != g_lucia_model : m != CC_DOLL_JASON))
        return;
    auto worn = capture(me);
    const auto by_piece = [](const Item& a, const Item& b) { return a.h != b.h ? a.h < b.h : a.v < b.v; };
    std::sort(worn.begin(), worn.end(), by_piece);
    if (worn.size() < 10 || worn != last || who != last_who) {
        last = std::move(worn), last_who = who, same = 0;
        return;
    }
    if (++same < 2)
        return;
    std::string& was = said[who == PERSCHAR_JASON ? 1 : 0];
    if (const char* why = orig_dirty(who, last)) {
        if (was != why)
            was = why, logf("back to the original: what %s wears is not kept as 'before' - %s", orig_name(who), why);
        next = g_now + 10.0;
        return;
    }
    k.before = last;
    const size_t cloth = static_cast<size_t>(std::count_if(last.begin(), last.end(), [](const Item& i) { return ol_clothing(i.h); }));
    const bool ok = orig_write(who);
    logf("back to the original: %s before the mod's first change kept - %zu pieces (%zu of them clothing)%s", orig_name(who), last.size(), cloth,
         ok ? "" : " - the file could not be written (kept for this session only)");
}
// "default": the editor's copy as the game made it (creator.inc, before anything of ours goes on it).
void orig_fresh(uint32_t who, const std::vector<Item>& fresh)
{
    OrigKeep* k = orig_slot(who);
    if (!k)
        return;
    orig_read(who);
    const size_t cloth = static_cast<size_t>(std::count_if(fresh.begin(), fresh.end(), [](const Item& i) { return ol_clothing(i.h); }));
    const bool head = who == PERSCHAR_LUCIA ? contains(fresh, g_lucia_face[0].h)
                                            : std::any_of(fresh.begin(), fresh.end(), [](const Item& i) { return in(zt::APPEAR, i.h); });
    if (fresh.size() < 10 || !cloth || !head) {
        logf("back to the original: a fresh copy of %s wears %zu pieces (%zu clothing, own head %d) - not kept as the default outfit", orig_name(who), fresh.size(), cloth,
             head ? 1 : 0);
        return;
    }
    std::vector<Item> a = fresh, b = k->deflt;
    const auto by_piece = [](const Item& x, const Item& y) { return x.h != y.h ? x.h < y.h : x.v < y.v; };
    std::sort(a.begin(), a.end(), by_piece);
    std::sort(b.begin(), b.end(), by_piece);
    if (a == b)
        return;
    k->deflt = std::move(a);
    const bool ok = orig_write(who);
    logf("back to the original: what the game gives a fresh %s kept as the default outfit - %zu pieces (%zu of them clothing)%s", orig_name(who), k->deflt.size(), cloth,
         ok ? "" : " - the file could not be written (kept for this session only)");
}

// The way back asked for in the editor: the outfit goes onto the editor's copy of them (when the editor is open on
// them) and onto them in the world (when they are played), each once, after their look machine has taken the look off.
struct OrigDue {
    uint32_t who = 0;
    double since = 0, next = 0;
    bool copy_done = false;
    std::vector<Item> list;
    const char* from = "";
    WdPut put;
    vise::NativeHandle on{};
    bool on_copy = false;
    bool world = false;  // the editor has closed since the press: the world part has its own 90 s
};
// one per character (review 12-11 #3: a single slot dropped Lucia's outfit still due when Jason was reverted next)
OrigDue g_orig_dues[2];
bool orig_pe_on() { return g_pe.on; }
inline OrigDue& orig_due_of(uint32_t who) { return g_orig_dues[who == PERSCHAR_JASON ? 1 : 0]; }
bool orig_due_for(uint32_t who) { return who && orig_due_of(who).who == who; }  // SMOOTH (close hold): their original outfit is still due
// the row's Undo: what is still due for them is not put on any more
void orig_cancel(uint32_t who)
{
    OrigDue& d = orig_due_of(who);
    if (!d.who)
        return;
    logf("back to the original: %s's outfit still due is not put on - the step was undone", orig_name(d.who));
    d.put.drop();
    d = OrigDue{};
}
bool orig_known(uint32_t who)
{
    if (who != PERSCHAR_LUCIA && who != PERSCHAR_JASON)
        return false;
    const OrigKeep& k = orig_read(who);
    return !k.before.empty() || !k.deflt.empty();
}
// what "Back to the original" will put on them, in the panel's words
std::string orig_what(uint32_t who)
{
    if (who != PERSCHAR_LUCIA && who != PERSCHAR_JASON)
        return "";
    const OrigKeep& k = orig_read(who);
    // note 7h B (owner 12-11 05:25: "Lucia Reset (and Jason reset) should put them back to their defaults THEIR ORIGINAL
    // DEFAULTS"): the game's default outfit of a fresh body first, what they wore before the mod only without it
    return !k.deflt.empty() ? "the game's default clothes" : !k.before.empty() ? "the clothes from before Modmee changed them" : "the clothes the game has them in now, with what they wore under the mod's pieces given back";
}
void orig_ask(uint32_t who)
{
    if (who != PERSCHAR_LUCIA && who != PERSCHAR_JASON)
        return;
    const OrigKeep& k = orig_read(who);
    OrigDue& g_orig_due = orig_due_of(who);
    g_orig_due.put.drop();
    g_orig_due = OrigDue{};
    if (k.before.empty() && k.deflt.empty()) {
        logf("back to the original: no outfit of %s's own is known yet - the clothes the game has them in stay; the wardrobe gives back what they wore under the mod's pieces (kinds kept: %zu)", orig_name(who), wd_cur().was.size());
        return;
    }
    g_orig_due.who = who;
    g_orig_due.since = g_now;
    g_orig_due.list = !k.deflt.empty() ? k.deflt : k.before;  // (note 7h B: their original defaults first)
    g_orig_due.from = !k.deflt.empty() ? "default" : "before";
    logf("back to the original: %s's '%s' outfit (%zu pieces) goes on once the look is off", orig_name(who), g_orig_due.from, g_orig_due.list.size());
}
// The editor's copy and the played one wear the same pieces (owner 04:08 UTC 12-11: "right now the menu and the real
// character are different"). Log only: one line once the copy is calm after the editor opened on the played one, one
// once the played one is calm after it closed (compared with what the copy wore last): what only one of them wears,
// equal=0|1, and both lists.
struct OrigMatch {
    int st = 0;  // 0 idle, 1 open: the copy not calm yet, 2 open: line written, 3 closed: the played one not calm yet
    double next = 0, since = 0;
    uint32_t who = 0;
    int same = 0;
    std::vector<Item> last, copy_seen;
    bool again = false;  // (note 7i) the copy's list went on once more after a line that was not equal
} g_orig_m;
std::vector<Item> orig_sorted(std::vector<Item> v)
{
    std::sort(v.begin(), v.end(), [](const Item& a, const Item& b) { return a.h != b.h ? a.h < b.h : a.v < b.v; });
    return v;
}
std::string orig_list(const std::vector<Item>& v)
{
    std::string s;
    char b[24];
    for (const auto& i : v) {
        snprintf(b, sizeof b, " %08x:%08x", i.h, i.v);
        s += b;
    }
    return s;
}
bool orig_match_say(const char* when, uint32_t who, const std::vector<Item>& copy, const std::vector<Item>& real, const char* note)
{
    const auto has = [](const std::vector<Item>& v, const Item& i) {
        return std::any_of(v.begin(), v.end(), [&](const Item& x) { return x.h == i.h && x.v == i.v; });
    };
    std::vector<Item> only_copy, only_real;
    for (const auto& i : copy)
        if (!has(real, i))
            only_copy.push_back(i);
    for (const auto& i : real)
        if (!has(copy, i))
            only_real.push_back(i);
    const bool eq = only_copy.empty() && only_real.empty() && !copy.empty();
    logf("match: %s - %s: the editor's copy %zu pieces, the played one %zu pieces, equal=%d%s; only on the copy:%s; only on the played one:%s", when,
         orig_name(who), copy.size(), real.size(), eq ? 1 : 0, note, only_copy.empty() ? " none" : orig_list(only_copy).c_str(),
         only_real.empty() ? " none" : orig_list(only_real).c_str());
    logf("match: %s - the copy:%s", when, orig_list(copy).c_str());
    logf("match: %s - the played one:%s", when, orig_list(real).c_str());
    return eq;
}
void orig_match_tick()
{
    OrigMatch& m = g_orig_m;
    if (g_now < m.next)
        return;
    m.next = g_now + 1.0;
    const bool open = g_cc.open && g_subj.on;
    if (m.st == 0) {
        if (!open || g_pe.on || (g_subj.who != PERSCHAR_LUCIA && g_subj.who != PERSCHAR_JASON) || g_subj.real_who != g_subj.who)
            return;  // the editor on the played Lucia or Jason only (their copy is a model of them)
        m = OrigMatch{};
        m.st = 1, m.who = g_subj.who, m.since = g_now, m.next = g_now + 1.0;
        return;
    }
    if (m.st == 1 || m.st == 2) {
        if (!open) {  // closed: the played one next
            m.st = 3, m.since = g_now, m.same = 0, m.last.clear();
            return;
        }
        if (g_subj.who != m.who) {
            m = OrigMatch{};
            return;
        }
        const CcDoll& d = g_doll;
        if (d.st != CcDoll::On || d.mir != 0 || d.veiled || wd_copy_asking() || !exists(d.h)) {
            m.same = 0;
            return;
        }
        auto cur = orig_sorted(capture(d.h));
        if (cur.empty() || cur != m.last) {
            m.last = std::move(cur), m.same = 0;
            return;
        }
        if (++m.same < 2)
            return;
        m.copy_seen = m.last;  // what the copy wears while calm: the close compares with the last of these
        if (m.st == 1) {
            const auto me = real_player_ped();
            if (!me.valid())
                return;
            char note[64];
            snprintf(note, sizeof note, " (%.1f s after the open)", g_now - m.since);
            orig_match_say("at the open", m.who, m.copy_seen, orig_sorted(capture(me)), note);
            m.st = 2;
        }
        return;
    }
    // m.st == 3: the editor closed; the played one calm (3 reads 1 s apart) after the look machines and the wardrobe are through
    if (g_who_played != m.who || open) {
        logf("match: at the close - %s is not the played one any more (or the editor opened again): no line", orig_name(m.who));
        m = OrigMatch{};
        return;
    }
    const auto me = real_player_ped();
    const bool late = g_now - m.since > 45.0;
    const bool busy = !me.valid() || g_wd_keep.st == 1 || g_own_back_real || coll_valid(g_pending) || g_ol_back_real || g_ol_kick_real || g_ol_backing_real;
    if (busy && !late) {
        m.same = 0;
        return;
    }
    auto cur = me.valid() ? orig_sorted(capture(me)) : std::vector<Item>{};
    if (!late && (cur.empty() || cur != m.last)) {
        m.last = std::move(cur), m.same = 0;
        return;
    }
    if (!late && ++m.same < 2)
        return;
    char note[64];
    if (late)
        snprintf(note, sizeof note, " (not calm within 45 s: read anyway)");
    else
        snprintf(note, sizeof note, " (%.1f s after the close)", g_now - m.since);
    // note 7i: the copy's list from the close is what went on her (wear_ui.inc) - compared with that
    const bool exact = wd_exact_live(m.who);
    if (!exact && m.copy_seen.empty()) {
        // closed before the copy was ever calm (12-11 01:02 local: Jason's editor open 4 s) - "the copy 0 pieces, equal=0"
        // was a false line: there is nothing of the copy's to compare with
        logf("match: at the close - the copy of %s was never calm while the editor was open: no line", orig_name(m.who));
        m = OrigMatch{};
        return;
    }
    const auto copy = exact ? orig_sorted(g_wd_exact.items) : m.copy_seen;
    const bool eq = orig_match_say(m.again ? "at the close, once more" : "at the close", m.who, copy, cur, note);
    if (!eq && !m.again && exact && wd_exact_again(m.who)) {
        logf("match: at the close - not equal: the copy's %zu pieces go on %s once more", copy.size(), orig_name(m.who));
        m.st = 3, m.since = g_now, m.same = 0, m.last.clear(), m.again = true, m.copy_seen = copy;
        return;
    }
    m = OrigMatch{};
}
void orig_tick_one(OrigDue& d);
void orig_tick()
{
    orig_watch();
    orig_match_tick();
    for (OrigDue& d : g_orig_dues)
        orig_tick_one(d);
}
void orig_tick_one(OrigDue& d)
{
    if (!d.who)
        return;
    if (!g_subj.on && !d.world) {  // the editor closed (or was not open): the 90 s count from here, not from the press
        d.world = true;
        d.since = g_now;
    }
    if (!(g_subj.on && d.copy_done) && g_now - d.since > 90.0) {  // done on the copy and the editor still open: wait for the close
        logf("back to the original: %s's outfit did not go on within 90 s%s - given up", orig_name(d.who), d.copy_done ? " (it is on the editor's copy)" : "");
        d.put.drop();
        d = OrigDue{};
        return;
    }
    if (g_now < d.next)
        return;
    d.next = g_now + 0.25;
    const bool copy = g_subj.on;
    if (copy && (g_subj.who != d.who || g_subj.cross || d.copy_done))
        return;  // the copy of the other one (or already done): theirs at the close
    if (!copy && g_who_played != d.who) {
        if (d.copy_done) {  // not played: the one in the world follows the editor's record of them (world copy)
            logf("back to the original: %s is not played - the one in the world follows the editor", orig_name(d.who));
            d.put.drop();
            d = OrigDue{};
        }
        return;
    }
    if (!copy && !who_fresh())
        return;
    const auto me = player_ped();
    if (!me.valid())
        return;
    if (d.put.st == 1) {
        if (me.lo != d.on.lo || me.hi != d.on.hi || copy != d.on_copy) {
            d.put.drop();
            return;
        }
        const int r = d.put.poll(me);
        if (r == 0)
            return;
        logf("back to the original: %s's '%s' outfit on %s=%d", orig_name(d.who), d.from, copy ? "the editor's copy" : "them in the world", r > 0 ? 1 : 0);
        if (r < 0) {
            d.next = g_now + 2.0;
            return;
        }
        if (copy)
            d.copy_done = true;
        else {
            logf("back to the original: %s is the original again - nothing of the mod's is chosen for them; the game's next save keeps this outfit", orig_name(d.who));
            d = OrigDue{};
        }
        return;
    }
    // their look machine first: the person's look off and its way back done (it puts their own body values back)
    if (d.who == PERSCHAR_LUCIA ? g_cfg.enabled || g_was_enabled || coll_valid(g_pending) || (g_own_back_real && !copy)
                                : g_ol.st != OlState::Off || (!copy && (g_ol_back_real || g_ol_kick_real || g_ol_backing_real)))
        return;
    // and the wardrobe: a put-on of the set (taken off by the row) still on its way would land after ours
    if (g_wd_keep.st == 1 || g_wd_copy.st == 1)
        return;
    if (g_now - d.since < 1.0)
        return;
    {
        vise::NativeCall nc{};
        if (call(0x5729033625EDA6F2ULL, nc) && nc.return_bool())  // _IS_CUTSCENE_PLAYING: after the cut
            return;
    }
    std::string why;
    if (!d.put.ask(d.list, &why)) {
        logf("back to the original: the game does not take %s's outfit now (%s) - asked again in 3 s", orig_name(d.who), why.c_str());
        d.next = g_now + 3.0;
        return;
    }
    d.on = me, d.on_copy = copy;
}
