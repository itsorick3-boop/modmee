// other_look.inc - "A person's whole look" for Jason: another adult's head, skin and body parts on him, his own
// clothes kept, and his own look back at a click. A small machine of its own beside Lucia's swap (which is not
// touched): it reads the person (someone in the world, or a hidden copy 10 m below that is deleted right after),
// keeps their pieces in memory, and puts them on through an outfit request.
// ADULTS ONLY, fail closed, fixed in code: the same check as "Become someone" (src_adult: a head from the game
// data's list of adult heads, nothing from a child's wardrobe, adult body length), and only for Jason himself.
// Credit: KLVS and Z-ROX (GPL-3.0) for the item tables and the outfit calls.
constexpr uint32_t OL_JASON = 0x072B3FF4u;  // joaat32("player_jason")
bool ol_clothing(uint32_t h)
{
    if (is_wearable(h) || h == 0x016A3A89u || h == 0xD4E2C10Du || h == 0x08006A1Cu)
        return true;
    if (is_known_identity(h))
        return false;
    return nk_defined_clothing(h);
}
struct OlState {
    enum St { Off, Find, Spawn, WaitSpawn, Hide, Settle, Hold, Apply, On, Back, Cached } st = Off;
    uint32_t who = 0;         // the character this state is for
    bool loaded = false;      // his file was read
    uint64_t model = 0;       // the person's model
    std::string label;        // their name for the panel
    vise::NativeHandle pick{}, src{};
    bool ours = false;
    bool kill = false;        // the hidden copy is done with: deleted at the next tick inside its own script
    double keep = 0;          // when the person's model was last asked for (it keeps their pieces usable)
    uintptr_t owner = 0;
    uint32_t owner_key = 0;   // the id of the script thread the hidden copy was made in (0: not readable)
    double kill_at = 0;       // when the hidden copy was first due to be deleted
    int kill_tries = 0;       // deletes asked for that left it standing
    SpawnTask task;
    double at = 0, t0 = 0, next = 0, settle_at = 0;
    int settle = 0, tries = 0;
    std::vector<Item> last_cap;
    std::vector<Item> items;  // the person's pieces that go onto him (no clothes)
    std::vector<Item> own;    // his own pieces that came off (no clothes)
    std::vector<Item> own_cloth;  // a look of the other sex: the clothes he wore when its person's clothes went on
    uint64_t cloth_model = 0;     // ... and the person whose clothes went on him (they come off with that look)
    std::vector<Item> settled;  // what he showed after the look went on: only a change from this is put right
    std::vector<uint32_t> shown;  // the look's own pieces (head, hair, skin ...) he showed after it went on (of shown_model)
    uint64_t shown_model = 0;
    std::vector<uint32_t> stays;  // his own pieces still on him right after the look went on: the game keeps them (until a load)
    double stays_at = 0;          // when: after 20 s they count again (a shop or the game's wardrobe has no loading screen)
    std::vector<uint32_t> kept;   // his own pieces the game puts on him whatever he is dressed in: not counted (until a load)
    std::vector<uint32_t> again_own;  // the look went on again for these pieces of his own alone (how the kept ones are told)
    int again_clash = 0;          // ... times in a row with one of them where the look has a piece of its own (kept at 3 all the same)
    std::vector<uint32_t> clash_own;  // ... and the pieces that count is of (others back: a new count)
    uint64_t kept_model = 0;      // ... both learnt with this person's look
    std::vector<uint32_t> flaky;  // pieces of the look the game shows and drops on its own: not counted (until a load)
    std::map<uint32_t, int> drops;  // pieces of the look gone by themselves (a second time makes them flaky)
    std::vector<uint32_t> drop_seen;  // pieces of the look off him now (counted once each time they go)
    std::vector<uint32_t> shown_best;  // the most of the look he showed after a put-on: looked for again after a load
    bool fresh = false;           // the look just went on: what he shows next is learnt (settled, shown)
    bool said_wait = false;       // the waiting between tries was written down
    std::vector<std::pair<uint32_t, float>> dofs, merged;
    uint32_t hold = 0xFFFFFFFF, coll = 0xFFFFFFFF;
    std::pair<uint64_t, uint64_t> hold_id{}, id{};
    bool was_on = false;      // a look was on when another was asked for
    // ... and whose it was, while that pick is under way: if the new look cannot be taken, the one he wears is still that
    // person's (ol_fail). Until 12-10 a pick that failed left the new person's model and name with the old pieces - the
    // other body (bodyswap.inc), the wardrobe's sex and the clothes of a look of the other sex all go by the model.
    uint64_t prev_model = 0, prev_cloth_model = 0;
    std::string prev_label;
    std::vector<Item> prev_items;
    std::vector<std::pair<uint32_t, float>> prev_dofs;
    bool cached = false;      // the pieces come from an earlier read of this person: no hidden copy
    bool read_only = false;   // "Read everyone": the person is read and kept in a file, nothing is put on anyone
    int read_result = 0;      // read_only: 1 read, -1 refused or failed
    uint16_t word = 0, word_old = 0;  // the game's request for the person's model with their own outfit
    uint32_t mid = INVALID_MODEL_ID;
    IdOut oid{};
} g_ol;
void ol_word_drop(uint16_t& w)
{
    if (w && g_base && site_ok(S_MODEL_REQUEST_RELEASE)) {
        auto f = reinterpret_cast<void (*)(uint16_t*)>(g_base + S_MODEL_REQUEST_RELEASE.rva);
        f(&w);
    }
    w = 0;
}
void ol_reset(uint32_t who)
{
    ol_word_drop(g_ol.word);
    ol_word_drop(g_ol.word_old);
    g_ol = OlState{};
    g_ol.who = who;
    g_ol.loaded = who != 0;
}
bool g_ol_kick_real = false;  // the editor closed with another look than the played one last got: the look goes on him
bool g_ol_picked_in_subj = false;  // a person's look was picked while the editor worked on his copy (even the same one again)
bool g_ol_kick_force = false;      // ... and the editor closed: the look goes on the played character anew, whatever he shows
uint64_t g_ol_real_model = 0;  // the person whose look the played one was last given (0: not known since this start)
bool g_ol_kick = false;  // the editor's stand-in came up: a look he wears is put on it
// "Own look" chosen in the editor goes onto the editor's copy; the played one still wears the person's look. These
// keep his own pieces (put aside when the look went on him) so the look machine takes the look off him too on close.
bool g_ol_back_real = false;       // the editor closed with his own look chosen: off the played character as well
bool g_ol_backing_real = false;    // that is running now (a failure leaves the machine off, not "on" with nothing)
// (12-11 01:35, the "monster" Jason: another man's head, hair, beard and body under his own sliders) When the mod's own
// put-ons last went onto the played one (his look machine) and onto the editor's copy (the stand-in's list of what the
// played one wears). A list read off a body in the same pass as such a put-on is still the body from before it: the
// wardrobe keepers wait for the body after it, and a put-on of theirs asked before it is dropped, never laid over it.
double g_ol_put_at = -1e9;
double g_wd_copy_mirror_at = -1e9;
std::vector<Item> g_ol_real_own;   // his own pieces, as the look machine had them for the played character
// ... and, when that look is one of the other sex: whose clothes came with it, and his own clothes put aside then. Until
// 12-10 these were lost when the copy got his own look back, and at the close the played one kept her clothes on his
// own body.
uint64_t g_ol_real_cloth_model = 0;
std::vector<Item> g_ol_real_own_cloth;
uintptr_t cc_doll_ptr();  // creator.inc: the editor's copy, 0 when none
// His own look as the game gives a fresh body of his (the editor's copy before anything of ours goes on it): his head,
// face and body pieces, no clothes. The way back to his own look uses these, not a list read off him while a look was
// on (12-09: that list had another man's body and no head - "own look" left him headless every time).
std::vector<Item> g_ol_base_own;
bool g_ol_own_asked = false;  // "own look" was chosen in the editor: on close it goes onto the played character too
std::filesystem::path ol_base_file() { return g_dir / L"modmee_base_072b3ff4.txt"; }
void ol_base_load()
{
    static bool done = false;
    if (done)
        return;
    done = true;
    FILE* f = _wfopen(ol_base_file().c_str(), L"rb");
    if (!f)
        return;
    unsigned a = 0, b = 0;
    while (fscanf(f, "%x %x", &a, &b) == 2 && g_ol_base_own.size() < 200)
        g_ol_base_own.push_back({a, b});
    fclose(f);
    if (std::none_of(g_ol_base_own.begin(), g_ol_base_own.end(), [](const Item& i) { return in(zt::APPEAR, i.h); }))
        g_ol_base_own.clear();  // not a whole head: not used
}
// From the fresh copy (creator.inc, once it stands): only a list with his appearance pieces (head, face) is kept.
void ol_base_take(const std::vector<Item>& fresh)
{
    std::vector<Item> b;
    for (const auto& i : fresh)
        if (!ol_clothing(i.h))
            b.push_back(i);
    const int heads = static_cast<int>(std::count_if(b.begin(), b.end(), [](const Item& i) { return in(zt::APPEAR, i.h); }));
    if (heads < 1 || b.size() < 5)
        return;
    std::vector<Item> x = b, y = g_ol_base_own;
    auto key = [](const Item& i) { return (static_cast<uint64_t>(i.h) << 32) | i.v; };
    std::sort(x.begin(), x.end(), [&](const Item& p, const Item& q) { return key(p) < key(q); });
    std::sort(y.begin(), y.end(), [&](const Item& p, const Item& q) { return key(p) < key(q); });
    if (x.size() == y.size() && std::equal(x.begin(), x.end(), y.begin(), [&](const Item& p, const Item& q) { return key(p) == key(q); }))
        return;
    g_ol_base_own = b;
    if (FILE* f = _wfopen(ol_base_file().c_str(), L"wb")) {
        for (const auto& i : b)
            fprintf(f, "%08x %08x\n", i.h, i.v);
        fclose(f);
    }
    logf("whole look: his own head and body as the game gives them: %zu pieces (%d appearance pieces) - kept for the way back to his own look", b.size(), heads);
}
bool ol_on() { return g_ol.st == OlState::On; }
bool ol_busy() { return g_ol.st != OlState::Off && g_ol.st != OlState::On; }
std::filesystem::path ol_file(uint32_t who)
{
    wchar_t fn[48];
    swprintf(fn, 48, L"modmee_whole_%08x.txt", who);
    return g_dir / fn;
}
void ol_save()
{
    if (!g_ol.who)
        return;
    if (g_ol.st != OlState::On) {
        DeleteFileW(ol_file(g_ol.who).c_str());
        return;
    }
    if (FILE* f = _wfopen(ol_file(g_ol.who).c_str(), L"wb")) {
        fprintf(f, "model %016llx\nlabel %s\n", (unsigned long long)g_ol.model, g_ol.label.c_str());
        for (const auto& i : g_ol.items)
            fprintf(f, "item %08x %08x\n", i.h, i.v);
        for (const auto& i : g_ol.own)
            fprintf(f, "own %08x %08x\n", i.h, i.v);
        if (g_ol.cloth_model)
            fprintf(f, "clothmodel %016llx\n", (unsigned long long)g_ol.cloth_model);
        for (const auto& i : g_ol.own_cloth)
            fprintf(f, "owncloth %08x %08x\n", i.h, i.v);
        for (const auto& [id, v] : g_ol.dofs)
            fprintf(f, "dof %08x %.6f\n", id, v);
        fclose(f);
    }
}
void ol_drop(uint32_t& c)
{
    if (coll_valid(c))
        coll_release(c);
    c = 0xFFFFFFFF;
}
// The person's pieces stay in memory through a collection that is kept requested.
bool ol_hold_make()
{
    ol_drop(g_ol.hold);
    g_ol.hold = coll_new();
    if (!coll_valid(g_ol.hold))
        return false;
    for (const auto& i : g_ol.items)
        coll_insert(g_ol.hold, i.h, i.v);
    internal_request(g_ol.hold);
    g_ol.hold_id = coll_request_id(g_ol.hold);
    return true;
}
void ol_load(uint32_t who)
{
    ol_drop(g_ol.hold);
    ol_drop(g_ol.coll);
    ol_reset(who);
    if (who != OL_JASON)
        return;
    FILE* f = _wfopen(ol_file(who).c_str(), L"rb");
    if (!f)
        return;
    char line[512];
    while (fgets(line, sizeof line, f)) {
        unsigned a = 0, b = 0;
        unsigned long long m = 0;
        float v = 0;
        if (sscanf(line, "model %llx", &m) == 1)
            g_ol.model = m;
        else if (!strncmp(line, "label ", 6))
            g_ol.label = trim(line + 6);
        else if (sscanf(line, "item %x %x", &a, &b) == 2 && g_ol.items.size() < 400)
            g_ol.items.push_back({a, b});
        else if (sscanf(line, "own %x %x", &a, &b) == 2 && g_ol.own.size() < 400)
            g_ol.own.push_back({a, b});
        else if (sscanf(line, "clothmodel %llx", &m) == 1)
            g_ol.cloth_model = m;
        else if (sscanf(line, "owncloth %x %x", &a, &b) == 2 && g_ol.own_cloth.size() < 200) {
            if (!std::binary_search(std::begin(zt::CHILD_ITEMS), std::end(zt::CHILD_ITEMS), a))  // never a child's piece (fail-closed)
                g_ol.own_cloth.push_back({a, b});
        }
        else if (sscanf(line, "dof %x %f", &a, &v) == 2 && g_ol.dofs.size() < 2000)
            g_ol.dofs.emplace_back(a, v);
    }
    fclose(f);
    // what was saved is checked again: only pieces with an adult head among them, nothing of a child's
    bool head = model_adult(g_ol.model), child = model_child(g_ol.model);
    for (const auto& i : g_ol.items) {
        head = head || std::binary_search(std::begin(zt::HEADS), std::end(zt::HEADS), i.h);
        child = child || std::binary_search(std::begin(zt::CHILD_ITEMS), std::end(zt::CHILD_ITEMS), i.h);
    }
    if (!head || child || g_ol.own.empty()) {
        logf("whole look: the saved look for %08x is not usable - his own look stays", who);
        ol_reset(g_ol.who);
        return;
    }
    ol_hold_make();
    g_ol.st = OlState::On;
    g_ol.next = g_now + 3.0;
    if (!g_subj.on)
        g_ol_real_model = g_ol.model;  // what the file says he wears: the played character wears it
    logf("whole look: %08x wears the look of %s since an earlier start (%zu pieces, %zu of his own put aside)", who, g_ol.label.c_str(), g_ol.items.size(), g_ol.own.size());
}
bool g_ol_bare = false;
std::vector<Item> g_ol_dress;  // the clothes he wore when Naked went on
void ol_prev_drop()
{
    g_ol.prev_model = 0, g_ol.prev_cloth_model = 0;
    g_ol.prev_label.clear();
    g_ol.prev_items.clear();
    g_ol.prev_dofs.clear();
}
void ol_fail(const char* why)
{
    g_ol_bare = false;  // Naked asked for through the look: not on after a failure (the clothes list stays for the next time the look goes on)
    logf("whole look: stopped - %s", why);
    if (!g_ol.read_only)
        g_cc_note = std::string("Could not take that look: ") + why + ".";
    ol_drop(g_ol.coll);
    if (g_ol.src.valid() && g_ol.ours)
        g_ol.kill = true;  // deleted from inside its own script (ol_tick)
    else
        g_ol.src = {};
    g_ol.pick = {};
    g_ol.cached = false;
    if (g_ol.read_only) {
        g_ol.read_result = -1;
        g_ol.st = OlState::Off;
        return;
    }
    ol_word_drop(g_ol.word);
    if (g_ol.was_on && !g_ol.own.empty()) {  // the look he wore before stays on
        if (g_ol.prev_model) {  // ... and it is that person's again: the one asked for never went on him
            const bool other = g_ol.model != g_ol.prev_model;
            g_ol.model = g_ol.prev_model, g_ol.cloth_model = g_ol.prev_cloth_model;
            g_ol.label = g_ol.prev_label;
            g_ol.items = g_ol.prev_items;
            g_ol.dofs = g_ol.prev_dofs;
            g_ol.merged.clear();
            if (other) {
                ol_hold_make();  // their pieces are the ones kept in memory again
                logf("whole look: he still wears the look of %s (%zu pieces)", g_ol.label.c_str(), g_ol.items.size());
            }
        }
        g_ol.word = g_ol.word_old;
        g_ol.word_old = 0;
        g_ol.st = OlState::On;
        g_ol.next = g_now + 2.0;
    } else {
        ol_word_drop(g_ol.word_old);
        ol_drop(g_ol.hold);
        g_ol.st = OlState::Off;
    }
    ol_prev_drop();
}
// The pieces of a person that go onto him: no clothes, body meshes only when the setting says so.
// lookfilter (12-11): and only the pieces look_off (wear_ui.inc) lets through - a piece no table knows that sits in no
// place of the body's own stays off (a woman's look came with a goatee line and a chin tuft), as does facial and chest
// hair when the look gives him a woman's body.
std::vector<Item> ol_pieces(const std::vector<Item>& all, uint64_t model)
{
    std::vector<Item> pieces;
    const bool woman = wd_sex_of_model(model) == 1;
    std::string lf;
    for (const auto& i : all) {
        if (ol_clothing(i.h))
            continue;
        if (is_body_mesh(i.h) && !g_cfg.body_meshes)
            continue;
        if (const int why = look_off(i.h, woman)) {
            char b[64];
            snprintf(b, sizeof b, "%08x@%08x%s ", i.h, wd_slot(i.h), why == 2 ? "(facial/chest hair)" : why == 3 ? "(ini)" : "");
            lf += b;
            continue;
        }
        pieces.push_back(i);
    }
    if (!lf.empty())
        logf("whole look: pieces of the person left off (no table knows them and they sit in no place of the body's own; piece@place): %s- modmee.ini look_keep=<piece or place> puts one back on, look_unknown=1 all of them",
             lf.c_str());
    return pieces;
}
// A person read before (modmee_person_<model>.txt, checked again when read): their model is asked for together
// with their own outfit, and the pieces go on without a hidden copy. Anything the game refuses: the copy after all.
bool ol_try_cached(uint64_t model)
{
    OlState& o = g_ol;
    PersonRead r;
    if (!g_wear_ok || !person_load(model, r) || !r.sure)  // a record without body controls: read from the person again
        return false;
    const auto pieces = ol_pieces(r.items, model);
    if (pieces.size() < 3)
        return false;
    const uint32_t mid = model_id_of(model);
    const auto outfits = model_outfits(model);
    IdOut oid{};
    if (mid == INVALID_MODEL_ID || outfits.empty() || !model_outfit_id(mid, outfits.front().first, oid))
        return false;
    const uint16_t w = request_model_wearing(mid, oid);
    if ((w & MODEL_REQUEST_INDEX_MASK) == 0)
        return false;
    o.word_old = o.word;
    o.word = w;
    o.mid = mid;
    o.oid = oid;
    o.items = pieces;
    o.dofs = r.dofs;
    o.merged.clear();
    o.cached = true;
    o.st = OlState::Cached;
    return true;
}
bool hv_on();
std::string hv_status();
void ol_uncache();
void hv_tick();
// Asked for from the panel. kind 0: his own look back, 1: the nearest person, 2: a person from the list.
void ol_ask(int kind, uint64_t model, const std::string& label)
{
    if (g_who_played != OL_JASON || g_ol.who != OL_JASON) {
        g_cc_note = "This page works for Lucia and Jason.";
        return;
    }
    if (hv_on()) {
        g_cc_note = "Still reading everyone (" + hv_status() + "): wait for it, or stop it on this page.";
        return;
    }
    if (ol_busy() || (g_ol.src.valid() && g_ol.ours)) {
        g_cc_note = "Still busy with the last choice: try in a moment.";
        // (SURPRISE 12-11: said in the log too - a pick lost this way looked like "does not apply properly")
        logf("whole look: the pick of %s is not taken - still busy with the last choice (%s)", label.empty() ? "a look" : label.c_str(),
             ol_busy() ? "that look is on its way" : "its hidden copy still stands");
        return;
    }
    const auto me = player_ped();
    if (!me.valid() || !exists(me))
        return;
    if (kind == 0) {
        ol_base_load();
        if (g_ol.st != OlState::On && (g_who_played != OL_JASON || g_ol_base_own.empty())) {
            g_cc_note = "He already wears his own look.";
            return;
        }
        if (g_subj.on)
            g_ol_own_asked = true;  // on close, the played character gets it as well
        g_ol.st = OlState::Back;
        g_ol.at = g_now;
        g_ol.tries = 0;
        g_cc_note = "His own look comes back in a moment.";
        return;
    }
    g_ol.was_on = g_ol.st == OlState::On;
    const std::string label_was = g_ol.label;
    g_ol.pick = {};
    g_ol_own_asked = false;
    if (g_subj.on)
        g_ol_picked_in_subj = true;  // on close the played character gets it too, also the same look again (12-09: after
                                     // waking his look could not be put on again by picking it, only by another one)
    if (kind == 1) {
        uintptr_t p = 0;
        vise::NativeHandle g{};
        uint64_t m = 0;
        float d = 0;
        // never himself: the played body (hidden where the editor's copy stands), the copy, or anyone of his model
        g_near_skip = {real_player_ptr(), cc_doll_ptr(), player_ptr()};
        g_near_skip_model = 0xFBF1DAE41545B75Dull;  // his model as the game plays him (CC_DOLL_JASON)
        const bool found = nearest_person(me, p, g, m, d);
        g_near_skip.clear();
        g_near_skip_model = 0;
        if (!found) {
            g_cc_note = "Nobody within 4 m.";
            return;
        }
        std::string why;
        if (!src_adult(capture(g), p, m, why)) {
            logf("whole look: the person %.1f m away (model %016llx) is refused - %s", d, (unsigned long long)m, why.c_str());
            g_cc_note = "Refused: adults only.";
            return;
        }
        g_ol.pick = g;
        model = m;
        g_ol.label = "the person next to him";
    } else {
        if (!model || model_id_of(model) == INVALID_MODEL_ID) {
            g_cc_note = "That is not a person model this game knows.";
            return;
        }
        g_ol.label = label;
    }
    ol_prev_drop();
    if (g_ol.was_on) {  // whose look he wears now: it stays that person's if this one cannot be taken (ol_fail)
        g_ol.prev_model = g_ol.model, g_ol.prev_cloth_model = g_ol.cloth_model;
        g_ol.prev_label = label_was;
        g_ol.prev_items = g_ol.items;
        g_ol.prev_dofs = g_ol.dofs;
    }
    g_ol.model = model;
    g_ol.st = OlState::Find;
    g_ol.t0 = g_ol.at = g_now;
    g_ol.next = 0;
    g_ol.tries = 0;
    g_ol.settle = 0;
    g_ol.read_only = false;
    g_ol.cached = false;
    g_ol.last_cap.clear();
    const bool c = kind == 2 && ol_try_cached(model);
    logf("whole look: asked for the look of %s (model %016llx)%s", g_ol.label.c_str(), (unsigned long long)model, c ? " - read before, no hidden copy" : "");
}
// What he should wear with the look on: his clothes as they are now, and the person's pieces.
// Naked with a person's look on (12-08): the look is put on again from the start without the clothes, and again
// with them when Naked goes off. Only that path has the person's model in memory; an outfit built straight from
// what he wears lost the head (the game's read leaves pieces out) or was refused (nobody of that model there).
// The clothes of the person of `model` as read before (their record, checked again when read): what a look of the
// other sex brings along. Empty when there is no record yet (looked for again a second later).
const std::vector<Item>& person_cloth(uint64_t model)
{
    static std::map<uint64_t, std::pair<std::vector<Item>, double>> cache;
    auto& e = cache[model];
    if (!model || !e.first.empty() || g_now < e.second)
        return e.first;
    e.second = g_now + 1.0;
    PersonRead r;
    if (person_load(model, r))
        for (const auto& i : r.items)
            if (ol_clothing(i.h) && !std::binary_search(std::begin(zt::CHILD_ITEMS), std::end(zt::CHILD_ITEMS), i.h))
                e.first.push_back(i);
    return e.first;
}
std::vector<Item> gt_game_cloth(uint32_t who);  // dressgate.inc: the clothes of the game's last own outfit for a main character
bool wd_at_work();                              // wear_ui.inc: the wardrobe is putting the body his look machine looks at right just now
// A look of the other sex is on him (or is being put on): a woman's on Jason.
bool ol_cross() { return g_ol.who == OL_JASON && g_ol.model && wd_sex_of_model(g_ol.model) == 1; }
std::vector<Item> ol_want(const std::vector<Item>& cur, const std::vector<Item>& pieces)
{
    // The person's pieces first, his clothes after: where both have a piece for the same place the game keeps
    // the later one (seen on Lucia 12-08: asked for first, her trousers lost to the person's bare legs).
    // His wardrobe set (hair, beard, tattoos, clothes ...) is laid over it last: wd_on_main.
    wd_sex_sync();  // the set for the body he shows with this list (a look of the other sex has its own)
    const bool look = &pieces == &g_ol.items;  // the look itself; else the way back to his own pieces
    std::vector<Item> w;
    std::string marks;  // #6: the person's freckles and moles left off (Freckles and moles: Off on the Body page)
    for (const auto& i : pieces) {
        if (look && g_cc_marks && (g_cc_marks & skin_mark(i.h))) {
            char b[16];
            snprintf(b, sizeof b, "%08x ", i.h);
            marks += b;
            continue;
        }
        if (!ol_clothing(i.h) || !contains(cur, i.h))
            w.push_back(i);
    }
    if (look)
        marks_note("on Jason", marks);
    if (g_ol_bare) {  // Naked is on: the look goes on without the clothes
        return wd_on_main(std::move(w), g_ol.who, true);
    }
    // A look of the other sex brings its person's own clothes: his are made for his own body (12-10: a man's jacket
    // and beard on a woman's body in the editor, her chest through his shirt). His own, as he wore them when hers went
    // on, are kept and go back on with the next look of his own sex or his own look.
    const std::vector<Item>* theirs = look && ol_cross() ? &person_cloth(g_ol.model) : nullptr;
    if (theirs && !theirs->empty()) {
        g_ol.cloth_model = g_ol.model;
        for (const auto& i : *theirs)
            if (!contains(w, i.h))
                w.push_back(i);
    } else {
        const std::vector<Item>* was = g_ol.cloth_model ? &person_cloth(g_ol.cloth_model) : nullptr;
        bool had = false;
        for (const auto& i : cur) {
            if (!ol_clothing(i.h) || contains(w, i.h))
                continue;
            if (was && contains(*was, i.h)) {
                had = true;  // the clothes of the look of the other sex that was on: they come off with it
                continue;
            }
            w.push_back(i);
        }
        if (had) {
            const std::vector<Item> game = g_ol.own_cloth.empty() ? gt_game_cloth(g_ol.who) : std::vector<Item>{};
            for (const auto& i : g_ol.own_cloth.empty() ? game : g_ol.own_cloth)
                if (!contains(w, i.h))
                    w.push_back(i);
        }
    }
    for (const auto& i : g_ol_dress)  // the clothes Naked took off go back on
        if (!contains(w, i.h))
            w.push_back(i);
    return wd_on_main(std::move(w), g_ol.who, un_manual_on());
}
// The naked switch builds his look from what the game says he wears, and that read leaves some of a person's
// pieces out (12-08: 27 put on, 23 read back; without them the head was gone). With a look on, the list becomes
// the look's pieces plus the clothes he wears, in the order the look itself asks for them.
bool ol_naked_fill(std::vector<Item>& worn)
{
    if (g_ol.st != OlState::On || g_ol.who != g_who_played || g_ol.items.empty() || worn.empty())
        return false;
    auto w = ol_want(worn, g_ol.items);
    if (w.size() == worn.size() && std::all_of(w.begin(), w.end(), [&](const Item& i) { return contains(worn, i.h); }))
        return false;  // (the same pieces: with a look of the other sex the count alone can agree while the clothes differ)
    worn = std::move(w);
    return true;
}
bool ol_naked(bool on)  // false: no look is on, the usual switch does it
{
    auto& o = g_ol;
    if (on) {
        if (o.st != OlState::On || o.who != g_who_played || o.items.empty() || o.kill)
            return false;
        const auto me = player_ped();
        if (!me.valid())
            return false;
        g_ol_dress.clear();
        for (const auto& i : capture(me))
            if (ol_clothing(i.h))
                g_ol_dress.push_back(i);
        if (g_ol_dress.empty())
            return false;
    } else if (!g_ol_bare)
        return false;
    g_ol_bare = on;
    logf("whole look: Naked %s - the look of %s goes on again %s (%zu clothing items)", on ? "on" : "off", o.label.c_str(), on ? "without the clothes" : "with the clothes", g_ol_dress.size());
    if (o.st == OlState::On) {
        o.was_on = true;
        o.st = OlState::Find;
        o.t0 = o.at = g_now;
        o.next = 0;
        o.settle = 0;
        o.last_cap.clear();
    }
    return true;
}
// #6: Freckles and moles switched on the Body page while a look is on him: the look goes on once more, so the
// person's skin marks come off (or back) now and not only at the next put-on. One put-on per press, nothing polled.
bool ol_marks_again(int zones)  // zones: those switched (1 face, 2 upper body, 4 legs)
{
    auto& o = g_ol;
    if (o.st != OlState::On || o.who != g_who_played || o.items.empty() || o.kill)
        return false;
    if (std::none_of(o.items.begin(), o.items.end(), [&](const Item& i) { return (skin_mark(i.h) & zones) != 0; }))
        return false;  // the person has no freckles or moles where the switch changed: nothing to put on again
    logf("whole look: freckles and moles switched (off now: %s%s%s%s) - the look of %s goes on again", g_cc_marks & 1 ? "face " : "", g_cc_marks & 2 ? "upper body " : "",
         g_cc_marks & 4 ? "legs " : "", g_cc_marks ? "" : "none", o.label.c_str());
    o.was_on = true;
    o.st = OlState::Find;
    o.t0 = o.at = g_now;
    o.next = 0;
    o.settle = 0;
    o.last_cap.clear();
    return true;
}
bool ol_same_pieces(const std::vector<Item>& a, const std::vector<Item>& b)
{
    std::vector<uint32_t> x, y;
    for (const auto& i : a)
        if (!ol_clothing(i.h))
            x.push_back(i.h);
    for (const auto& i : b)
        if (!ol_clothing(i.h))
            y.push_back(i.h);
    std::sort(x.begin(), x.end());
    std::sort(y.begin(), y.end());
    return x == y;
}
// His own body-control values with the person's on top, for the body sliders to work from.
const std::vector<std::pair<uint32_t, float>>* ol_shape(const std::vector<std::pair<uint32_t, float>>& own)
{
    if (g_ol.st != OlState::On || g_ol.dofs.empty() || g_ol.who != g_who_played)
        return &own;
    if (g_ol.merged.size() != own.size()) {
        g_ol.merged = own;
        int n = 0;
        for (auto& [id, v] : g_ol.merged) {
            const auto it = std::find_if(g_ol.dofs.begin(), g_ol.dofs.end(), [&](const auto& q) { return q.first == id; });
            if (it != g_ol.dofs.end())
                v = it->second, ++n;
        }
        logf("whole look: %d of his %zu body controls take the person's values", n, own.size());
    }
    return &g_ol.merged;
}
bool un_manual_on();
// The pieces read before could not be used: the person is read from the world or a hidden copy after all.
void ol_uncache()
{
    OlState& o = g_ol;
    ol_word_drop(o.word);
    o.word = o.word_old;
    o.word_old = 0;
    o.cached = false;
    DeleteFileW(person_file(o.model).c_str());
    o.st = OlState::Find;
    o.at = g_now;
    o.next = 0;
    o.tries = 0;
    o.settle = 0;
    o.last_cap.clear();
}
// A hidden copy of ours is deleted for sure, or said to be left. The game deletes a ped only for the script thread it
// was made in and does nothing for any other caller - also not for another thread of the same program, which is all
// the program check (in_owner_script) can tell. Read everyone lost about one copy in five that way: each stayed in the
// world with its model, and the game gave up after some 110 of them (12-11). So the thread's id is compared too, the
// ped is looked for again after the delete, and the handle is kept for the next try while it still stands.
int g_ol_copies_made = 0, g_ol_copies_gone = 0, g_ol_copies_left = 0, g_ol_copies_other = 0;
bool ol_in_copy_script()
{
    const OlState& o = g_ol;
    if (!in_owner_script(o.owner))
        return false;
    if (!o.owner_key || cur_script_key() == o.owner_key)
        return true;
    if (++g_ol_copies_other <= 5 || g_ol_copies_other % 100 == 0)
        logf("whole look: the hidden copy's program runs here in another thread (id %08x, made under %08x) - not deleted from this one (%d times now)", cur_script_key(),
             o.owner_key, g_ol_copies_other);
    return false;
}
// True once the copy is gone or given up on (120 s): nothing of it is held any more.
void hv_stop(const char* why);
bool ol_copy_delete(const char* what)
{
    OlState& o = g_ol;
    if (!o.src.valid() || !o.ours) {
        o.kill = false;
        return true;
    }
    if (!o.kill_at)
        o.kill_at = g_now;
    bool gone = false;
    if (ol_in_copy_script()) {
        gone = delete_ped_checked(o.src);
        if (gone) {
            ++g_ol_copies_gone;
            if (o.kill_tries)
                logf("whole look: the hidden copy is gone at try %d, %.2f s after it was done with (%s)", o.kill_tries + 1, g_now - o.kill_at, what);
        } else if (++o.kill_tries == 2 || o.kill_tries % 200 == 0) {
            logf("whole look: the hidden copy still stands after %d deletes over %.2f s (script id %08x, made under %08x; %s)", o.kill_tries, g_now - o.kill_at,
                 cur_script_key(), o.owner_key, what);
        }
    }
    if (!gone) {
        if (g_now - o.kill_at <= 120)
            return false;
        // its script is gone or the game keeps it: left alone (never touched from another script), and no more copies are made in a row
        ++g_ol_copies_left;
        logf("whole look: the hidden copy could not be deleted in 120 s (%d deletes asked; %s) - it is left where it is", o.kill_tries, what);
        o.src = {};
        hv_stop("stopped, a hidden copy could not be deleted");
    }
    o.ours = o.kill = false;
    o.kill_at = 0;
    o.kill_tries = 0;
    return true;
}
// "Read everyone": each person on the list is read once from a hidden copy (10 m below, deleted right after) and
// kept in a file, so that every later pick needs no copy. Nothing is put on anyone. Same adults-only check.
struct Harvest {
    bool on = false;
    size_t idx = 0;
    int done = 0, refused = 0, known = 0;
    int made0 = 0, gone0 = 0, left0 = 0;  // the hidden-copy counts when it started
    uint64_t cur = 0;
    double t0 = 0, at = 0;
    std::vector<uint64_t> tried;
} g_hv;
bool hv_on() { return g_hv.on; }
void hv_start()
{
    if (g_hv.on)
        return;
    if (g_ol.st != OlState::Off) {
        g_cc_note = "Take his own look back first, then read everyone.";
        return;
    }
    g_hv = Harvest{};
    g_hv.on = true;
    g_hv.t0 = g_now;
    g_hv.made0 = g_ol_copies_made, g_hv.gone0 = g_ol_copies_gone, g_hv.left0 = g_ol_copies_left;
    logf("read everyone: started, %zu people on the list", g_people.size());
}
void hv_stop(const char* why)
{
    if (!g_hv.on)
        return;
    g_hv.on = false;
    logf("read everyone: %s after %.0f s - %d read now, %d known before, %d refused or not readable; hidden copies: %d made, %d deleted, %d left standing", why,
         g_now - g_hv.t0, g_hv.done, g_hv.known, g_hv.refused, g_ol_copies_made - g_hv.made0, g_ol_copies_gone - g_hv.gone0, g_ol_copies_left - g_hv.left0);
    g_cc_note = "Reading people: " + std::string(why) + ".";
}
std::string hv_status()
{
    char b[96];
    snprintf(b, sizeof b, "%zu of %zu", std::min(g_hv.idx, g_people.size()), g_people.size());
    return b;
}
void hv_tick()
{
    Harvest& h = g_hv;
    OlState& o = g_ol;
    if (!h.on || o.st != OlState::Off || (o.src.valid() && o.ours))
        return;  // busy, or the last hidden copy is not deleted yet
    if (h.cur) {  // the one just read
        if (o.read_result > 0)
            ++h.done;
        else
            ++h.refused;
        model_unneeded(h.cur);  // their model may leave memory again
        h.cur = 0;
        o.read_only = false;
        o.read_result = 0;
        h.at = g_now;
    }
    if (g_now - h.at < 0.1)
        return;
    while (h.idx < g_people.size()) {
        const uint64_t m = vise::game::model_hash64(g_people[h.idx].first.c_str());
        const std::string label = g_people[h.idx].second;
        ++h.idx;
        if (!m || model_child(m) || model_id_of(m) == INVALID_MODEL_ID || std::find(h.tried.begin(), h.tried.end(), m) != h.tried.end())
            continue;
        if (PersonRead pr; person_known(m) && person_load(m, pr) && pr.sure) {  // a record without body controls is read again
            ++h.known;
            continue;
        }
        h.tried.push_back(m);
        h.cur = m;
        o.model = m;
        o.label = label;
        o.pick = {};
        o.read_only = true;
        o.read_result = 0;
        o.cached = false;
        o.was_on = false;
        o.st = OlState::Find;
        o.t0 = o.at = g_now;
        o.next = 0;
        o.tries = 0;
        o.settle = 0;
        o.last_cap.clear();
        if (h.idx % 10 == 0)
            logf("read everyone: %zu of %zu (%d read, %d refused or not readable)", h.idx, g_people.size(), h.done, h.refused);
        return;
    }
    hv_stop("finished");
}
void ol_tick()
{
    const uint32_t who = g_who_played;
    if (!who)
        return;
    // lookfilter: a look read in the first seconds (before the places of the game's pieces were known) is gone through once more
    if (static bool pruned = false; !pruned && look_places_known()) {
        pruned = true;
        if (g_ol.model && !g_ol.items.empty()) {
            const size_t n0 = g_ol.items.size();
            auto kept = ol_pieces(g_ol.items, g_ol.model);
            if (kept.size() != n0 && kept.size() >= 3) {
                g_ol.items = std::move(kept);
                logf("whole look: %zu of the look's pieces are off its list now that the places are known (they go with the look's next put-on)", n0 - g_ol.items.size());
            }
        }
    }
    if (!g_ol.loaded || g_ol.who != who) {
        // a hidden copy of ours is still there: deleted first, from inside its own script
        if (!ol_copy_delete("the played character changed"))
            return;
        ol_load(who);
    }
    OlState& o = g_ol;
    if (o.kill)  // the hidden copy is done with
        ol_copy_delete("done with");
    hv_tick();
    if (!who_fresh())
        return;  // the game plays the other character already (plugin.cpp: who_fresh): his look is not this body's
    if (g_ol_back_real && !g_subj.on) {  // his own look was chosen in the editor: now off the played character himself
        g_ol_back_real = false;
        ol_base_load();
        if (who == OL_JASON && o.st == OlState::Off && (!g_ol_real_own.empty() || !g_ol_base_own.empty())) {
            if (!g_ol_real_own.empty())
                o.own = g_ol_real_own;
            if (g_ol_real_cloth_model) {  // the clothes of a look of the other sex come off him with it, his own go back on
                o.cloth_model = g_ol_real_cloth_model, o.own_cloth = g_ol_real_own_cloth;
                g_ol_real_cloth_model = 0, g_ol_real_own_cloth.clear();
            }
            o.st = OlState::Back, o.at = g_now, o.tries = 0;
            g_ol_backing_real = true;
            // (12-11 02:05: with Naked on the way back waits - "Switch Naked off first" - and is asked again each pass:
            // this line came 30 times a second, 1000+ lines. Said once, then every 30 s with the count.)
            static double said = -1e9;
            static int again = 0;
            if (g_now - said > 30.0) {
                if (again)
                    logf("whole look: the editor closed with his own look - it goes back on the played character himself (asked %d more times meanwhile: Naked is on, it waits)", again);
                else
                    logf("whole look: the editor closed with his own look - it goes back on the played character himself");
                said = g_now, again = 0;
            } else
                ++again;
        }
    }
    if ((who != OL_JASON && !o.read_only) || o.st == OlState::Off)
        return;
    // the person's model stays asked for while their look is wanted or worn: their pieces stay usable
    if (o.model && o.st >= OlState::Settle && g_now - o.keep > 2.0) {
        request_model(o.model);
        o.keep = g_now;
    }
    const auto me = player_ped();
    if (!me.valid() || !exists(me))
        return;
    {  // the body watched changed (the editor's copy came or went): what it shows is learnt anew, no retry is counted
        // (each switch used to count as "his pieces changed", and after four he was left as he was)
        static uintptr_t watched = 0;
        static bool watched_hers = false;
        const uintptr_t body = player_ptr();
        if (body != watched) {
            watched = body;
            if (o.st == OlState::On)
                o.settled.clear(), o.tries = 0;  // a kick (g_ol_kick, g_ol_kick_real) still forces it on, below
        }
        // To or from a stand-in that is the body of the look's own person (g_subj.cross): on her own body the look shows
        // other pieces than on his. Which of them show is learnt anew from the body watched now - none of them counts as
        // "gone from him", and the look is not put on again just for that.
        if (const bool hers = g_subj.on && g_subj.cross; hers != watched_hers) {
            watched_hers = hers;
            o.shown_model = 0, o.drop_seen.clear();
        }
    }
    switch (o.st) {
    case OlState::Find: {
        auto found = peds_of_model(o.model, me);
        if (o.pick.valid()) {
            const auto it = std::find_if(found.begin(), found.end(), [&](const auto& f) { return f.second.lo == o.pick.lo && f.second.hi == o.pick.hi; });
            if (it != found.end())
                std::swap(*it, found.front());
            o.pick = {};
        }
        if (!found.empty()) {
            o.src = found.front().second;
            o.ours = false;
            o.kill = false;
            logf("whole look: found them in the world after %.2f s", g_now - o.t0);
            o.at = g_now - 10;
            o.st = OlState::Settle;
            return;
        }
        if (g_now < o.next)
            return;
        o.next = g_now + 0.05;
        request_model(o.model);
        if (!model_loaded(o.model)) {
            if (g_now - o.t0 > 25)
                ol_fail("that person's model did not load in 25 s");
            return;
        }
        if (!g_spawn_ok) {
            ol_fail("this game build is not the one the hidden copy was made for");
            return;
        }
        logf("whole look: their model loaded after %.2f s", g_now - o.t0);
        o.st = OlState::Spawn;
        o.at = g_now;
        return;
    }
    case OlState::Spawn: {
        auto pos = coords_of(me);
        if (pos.x == 0 && pos.y == 0 && pos.z == 0)
            return;
        pos.z -= 10.f;
        // made from a script that runs often (the copy can only be touched from it); any script after a second
        if (!prog_frequent() && g_now - o.at < 2.0)
            return;
        // only some of the game's scripts can make a ped: tried every tick until one of those is running
        if (!spawn_ped(o.model, pos, 0.f, o.task).empty()) {
            if (g_now - o.at > 30)
                ol_fail("a hidden copy of that person could not be made");
            return;
        }
        o.st = OlState::WaitSpawn;
        return;
    }
    case OlState::WaitSpawn: {
        vise::NativeHandle h{};
        const int r = spawn_poll(o.task, h, 20.0);
        if (r == 0)
            return;
        if (r < 0 || !exists(h)) {
            if (++o.tries >= 3)
                ol_fail("the hidden copy did not appear");
            else
                o.st = OlState::Spawn, o.at = g_now;
            return;
        }
        o.src = h;
        o.ours = true;
        o.kill = false;
        o.kill_at = 0, o.kill_tries = 0;
        ++g_ol_copies_made;
        logf("whole look: the hidden copy is there after %.2f s (its script runs %.1f times a second, the busiest that can %.1f)", g_now - o.t0, g_prog_cur, g_prog_best);
        o.owner = o.task.prog;
        o.owner_key = o.task.key;
        o.at = g_now;
        o.st = OlState::Hide;
        return;
    }
    case OlState::Hide: {
        if (!in_owner_script(o.owner)) {
            if (g_now - o.at > 30) {  // left alone: it is never touched from another script
                o.src = {};
                o.ours = false;
                ol_fail("the hidden copy's script stopped running");
            }
            return;
        }
        if (!exists(o.src)) {
            o.src = {};
            o.ours = false;
            ol_fail("the hidden copy is gone");
            return;
        }
        hide_ped(o.src);
        o.at = g_now;
        o.st = OlState::Settle;
        return;
    }
    case OlState::Settle: {
        if (o.ours && !in_owner_script(o.owner))
            return;  // a ped of ours is only touched from inside its own script
        if (g_now < o.next)
            return;
        o.next = g_now + 0.1;
        if (!exists(o.src)) {
            o.src = {};
            o.ours = false;
            ol_fail("that person is gone");
            return;
        }
        if (g_now - o.at < 0.15)
            return;
        const auto outfit = capture(o.src);
        if (!outfit.empty() && outfit == o.last_cap)
            ++o.settle;
        else
            o.settle = 0, o.settle_at = g_now;
        o.last_cap = outfit;
        // settled: what they show has not changed for 0.3 s (the copy's script may only run twice a second)
        if ((o.settle < 1 || g_now - o.settle_at < 0.3) && g_now - o.at < 20)
            return;
        // their body controls can arrive a moment after their pieces: wait for them, 3 s at most
        if (g_now - o.at < 3.0 && read_body(ped_ptr_of(o.src, o.model)).empty())
            return;
        uint32_t ca = coll_new();
        std::vector<Item> all;
        if (coll_valid(ca) && coll_capture_appearance(ca, o.src))
            all = coll_items(ca);
        for (const auto& i : outfit)
            if (!contains(all, i.h)) {
                all.push_back(i);
                if (coll_valid(ca))
                    coll_insert(ca, i.h, i.v);
            }
        const uintptr_t mp = ped_ptr_of(o.src, o.model);
        std::string why;
        const bool adult = src_adult(all, mp, o.model, why);  // on what was just read; anything unreadable is a no
        std::vector<std::pair<uint32_t, float>> dofs;
        if (adult)
            dofs = read_body(mp);
        // The collection read from the person themself is the one kept requested: their pieces stay in memory
        // after a hidden copy is deleted (a collection filled by hand afterwards was refused 5 pieces).
        if (adult)  // kept in a file: the next pick of this person needs no hidden copy
            person_save({o.model, src_stature(mp), frame_of(mp), all, dofs, !o.read_only});
        if (adult)
            logf("read: %s (model %016llx) has %zu body controls %.2f s after the copy stood", o.label.c_str(), (unsigned long long)o.model, dofs.size(), g_now - o.at);
        if (o.read_only) {
            ol_drop(ca);
            if (o.ours)
                o.kill = true;
            else
                o.src = {};
            if (!adult) {
                logf("read everyone: %s (model %016llx) is refused - %s", o.label.c_str(), (unsigned long long)o.model, why.c_str());
                not_offered_add(o.model);
            }
            o.read_result = adult ? 1 : -1;
            o.st = OlState::Off;
            return;
        }
        if (adult && coll_valid(ca)) {
            ol_drop(o.hold);
            o.hold = ca;
            ca = 0xFFFFFFFF;
            internal_request(o.hold);
            o.hold_id = coll_request_id(o.hold);
        }
        ol_drop(ca);
        // a hidden copy stays until the look is on (the game refused pieces of a person no longer there);
        // someone in the world is not ours and is let go of here
        if (!o.ours)
            o.src = {};
        if (!adult) {
            logf("whole look: model %016llx is refused - %s", (unsigned long long)o.model, why.c_str());
            logf("whole look: what was read from them (%zu items): %s", all.size(), dump(all).c_str());
            ol_fail("refused: adults only");
            return;
        }
        const std::vector<Item> pieces = ol_pieces(all, o.model);
        if (pieces.size() < 3) {
            ol_fail("that person's look could not be read");
            return;
        }
        logf("whole look: read %zu items from %s after %.2f s, %zu of them go onto him, %zu body controls", all.size(), o.label.c_str(), g_now - o.t0, pieces.size(), dofs.size());
        o.items = pieces;
        o.dofs = dofs;
        o.merged.clear();
        o.st = OlState::Hold;
        o.at = g_now;
        return;
    }
    case OlState::Hold: {
        if (!coll_valid(o.hold)) {
            ol_fail("no free outfit");
            return;
        }
        if (!request_loaded(o.hold_id)) {
            if (o.cached && g_now - o.at > 6) {
                logf("whole look: the pieces read before did not load in 6 s - reading the person from a hidden copy instead");
                ol_uncache();
            } else if (g_now - o.at > 30)
                ol_fail("that person's pieces did not load in 30 s");
            return;
        }
        if (un_manual_on() && !g_ol_bare) {
            ol_fail("switch Naked off first");
            return;
        }
        const auto cur = capture(me);
        bool child = false;
        for (const auto& i : cur)
            child = child || std::binary_search(std::begin(zt::CHILD_ITEMS), std::end(zt::CHILD_ITEMS), i.h);
        if (cur.empty() || child) {
            ol_fail("what he wears could not be read");
            return;
        }
        // (Nothing of his own is read off a stand-in that is the body of the look's own person, g_subj.cross: what she
        // wears is hers.)
        const bool hers = g_subj.on && g_subj.cross;
        if ((!o.was_on || o.own.empty()) && !hers) {  // his own pieces, put aside once: never those of a look he already wears
            o.own.clear();
            for (const auto& i : cur)
                if (!ol_clothing(i.h))
                    o.own.push_back(i);
        }
        if (!hers) {  // his own clothes as he wears them now, for the way back from a look of the other sex - unless what he
                      // wears is such a look's (then the ones kept before stand)
            const std::vector<Item>* was = o.cloth_model ? &person_cloth(o.cloth_model) : nullptr;
            std::vector<Item> mine;
            bool theirs_on = false;
            for (const auto& i : cur)
                if (ol_clothing(i.h)) {
                    if (was && contains(*was, i.h))
                        theirs_on = true;
                    else
                        mine.push_back(i);
                }
            if (!theirs_on)
                o.own_cloth = std::move(mine);
        }
        const auto want = ol_want(cur, o.items);
        o.coll = coll_new();
        int refused = 0;
        std::string ref;
        if (!coll_valid(o.coll)) {
            ol_fail("no free outfit");
            return;
        }
        std::vector<uint32_t> bad_h;
        insert_items(o.coll, want, &refused, &ref, &bad_h);
        for (uint32_t h : bad_h)
            wd_extra_refused(h);  // a person's own piece of his wardrobe set (laid over the look in ol_want): left out, the look goes on
        if (refused > 0) {
            ol_drop(o.coll);
            if (o.cached && g_now - o.at > 1.5) {
                logf("whole look: the game refused %d of the pieces read before (%s) - reading the person from a hidden copy instead", refused, ref.c_str());
                ol_uncache();
                return;
            }
            if (g_now - o.at > 8) {
                logf("whole look: the game refused %d pieces (%s)", refused, ref.c_str());
                ol_fail("the game refused some of that person's pieces");
            }
            return;
        }
        internal_request(o.coll);
        o.id = coll_request_id(o.coll);
        o.st = OlState::Apply;
        o.at = g_now;
        return;
    }
    case OlState::Apply:
    case OlState::Back: {
        if (o.st == OlState::Back && !coll_valid(o.coll)) {
            if (un_manual_on()) {
                g_cc_note = "Switch Naked off first.";
                if (g_ol_backing_real)  // the played one: his own look is asked for again once Naked is off
                    g_ol_backing_real = false, g_ol_back_real = true, o.st = OlState::Off;
                else
                    o.st = OlState::On;
                return;
            }
            const auto cur = capture(me);
            if (cur.empty())
                return;
            ol_base_load();
            const bool base = o.who == OL_JASON && !g_ol_base_own.empty();
            // his own head and body as the game gives them (else the list put aside when the look went on), his clothes after
            const auto want = ol_want(cur, base ? g_ol_base_own : o.own);
            logf("whole look: the way back - %zu pieces of his own (%s) with the clothes he wears", want.size(), base ? "as the game gives a fresh body of his" : "as put aside");
            o.coll = coll_new();
            if (!coll_valid(o.coll))
                return;
            int refused = 0;
            insert_items(o.coll, want, &refused, nullptr);
            internal_request(o.coll);
            o.id = coll_request_id(o.coll);
            o.at = g_now;
            return;
        }
        if (!request_loaded(o.id)) {
            if (g_now - o.at > 30) {
                ol_drop(o.coll);
                if (o.st == OlState::Back) {
                    logf("whole look: his own look did not load in 30 s - the person's look stays on");
                    g_cc_note = "His own look did not load: try again.";
                    o.st = g_ol_backing_real ? OlState::Off : OlState::On;
                    g_ol_backing_real = false;
                } else
                    ol_fail("the look did not load in 30 s");
            }
            return;
        }
        const bool ok = apply_request(me, o.id);
        if (ok && !g_subj.on)
            g_ol_put_at = g_now;
        ol_drop(o.coll);
        if (o.st == OlState::Back) {
            logf("whole look: his own look back=%d after %.2f s%s", ok, g_now - o.at, g_subj.on ? " (on the editor's copy)" : "");
            if (ok) {
                if (g_subj.on && g_ol_real_model)  // the played one still wears the look: his own pieces are kept for the close
                    g_ol_real_own = o.own, g_ol_real_cloth_model = o.cloth_model, g_ol_real_own_cloth = o.own_cloth;
                else if (!g_subj.on)
                    g_ol_real_model = 0, g_ol_real_own.clear(), g_ol_real_cloth_model = 0, g_ol_real_own_cloth.clear();
                g_ol_backing_real = false;
                ol_drop(o.hold);
                ol_reset(o.who);
                ol_save();
                g_cc_note = "His own look is back.";
            } else {
                o.st = g_ol_backing_real ? OlState::Off : OlState::On;
                g_ol_backing_real = false;
                g_cc_note = "His own look could not be put back: try again.";
            }
            return;
        }
        logf("whole look: the look of %s on=%d after %.2f s (%.2f s since asked)", o.label.c_str(), ok, g_now - o.at, g_now - o.t0);
        if (o.src.valid() && o.ours)
            o.kill = true;
        if (!ok) {
            ol_fail("the game did not put the look on");
            return;
        }
        ol_word_drop(o.word_old);
        if (!o.cached)
            ol_word_drop(o.word);
        ol_prev_drop();  // it is on: no earlier look to fall back to
        o.st = OlState::On;
        o.was_on = false;
        if (!g_ol_bare)
            g_ol_dress.clear();
        o.settled.clear();
        o.fresh = true;
        o.next = g_now + 2.0;
        ol_save();
        g_cc_note = "He now wears the look of " + o.label + ".";
        if (!g_subj.on)
            g_ol_real_model = o.model, g_ol_real_own = o.own, g_ol_real_cloth_model = 0, g_ol_real_own_cloth.clear();
        return;
    }
    case OlState::On: {
        // The game puts his own head back with other clothes or after a cut: the look is put on again, with the
        // clothes he wears then. Only a change from what he showed after the last time counts.
        if (g_ol_kick) {
            g_ol_kick = false;
            if (g_subj.on)
                o.settled = {Item{1u, 1u}}, o.tries = 0, o.next = 0;
        }
        if (g_ol_kick_real && !g_subj.on) {
            g_ol_kick_real = false;
            o.settled = {Item{1u, 1u}}, o.tries = 0, o.next = 0;
            logf("whole look: the editor closed - the look of %s is put on the played character himself", o.label.c_str());
        }
        if (g_ol_kick_force && !g_subj.on && !o.kill && !(un_manual_on() && !g_ol_bare)) {  // picked again: put on anew
            g_ol_kick_force = false;
            logf("whole look: %s was picked in the editor - put on him anew", o.label.c_str());
            o.tries = 0, o.was_on = true, o.st = OlState::Find, o.t0 = o.at = g_now, o.next = 0, o.settle = 0;
            o.last_cap.clear();
            // owner 12-10: "the clothes in the editor do not match my character after I exit". The copy wore the person's
            // record (read before, no hidden copy); a new hidden copy of the same model is dressed by the game afresh and
            // can bring other pieces. The record goes on him, as on the copy; only without one is the person read again.
            o.read_only = false, o.cached = false;
            if (ol_try_cached(o.model))
                logf("whole look: %s - the pieces the editor showed (their record, no hidden copy)", o.label.c_str());
            return;
        }
        if (g_now < o.next || (un_manual_on() && !g_ol_bare))
            return;
        o.next = g_now + 0.75;  // looked at often: his own look back (bed, a shop) is put right within a second or two
        {  // a loading screen or a black screen (sleep, a cut, a save loaded) is over: the tries count afresh
            static uint32_t load_seen = 0;
            if (load_seen != g_load_over_gen) {
                load_seen = g_load_over_gen, o.tries = 0, o.said_wait = false, o.stays.clear(), o.flaky.clear(), o.drops.clear(), o.drop_seen.clear();
                o.kept.clear(), o.again_own.clear(), o.again_clash = 0, o.clash_own.clear();
                if (o.shown_model == o.model && o.shown_best.size() > o.shown.size())
                    o.shown = o.shown_best;  // after sleep or a cut all of the look is looked for again
            }
        }
        const auto cur = capture(me);
        if (cur.empty())
            return;
        // What he should wear with the look (his wardrobe set laid over it), and his own pieces that the look takes off
        // him (his head, his face ...) that are on him again: one of those back is the look gone - the game put his own
        // back (sleep, a shop, a cut, a new start of the game). Pieces his body shares with the look's never count.
        const auto want0 = ol_want(cur, o.items);
        auto own_on = [&](uint32_t h) { return !ol_clothing(h) && contains(cur, h) && !contains(want0, h) && !contains(o.items, h); };
        if (!o.stays.empty() && g_now - o.stays_at > 20.0)
            o.stays.clear();
        if (o.kept_model != o.model)  // another person's look: learnt anew
            o.kept.clear(), o.again_own.clear(), o.again_clash = 0, o.clash_own.clear(), o.kept_model = o.model;
        auto kept = [&](uint32_t h) { return std::find(o.kept.begin(), o.kept.end(), h) != o.kept.end(); };
        size_t back = 0;
        for (const auto& i : o.own)
            back += own_on(i.h) && !kept(i.h) && std::find(o.stays.begin(), o.stays.end(), i.h) == o.stays.end();
        auto flaky = [&](uint32_t h) { return std::find(o.flaky.begin(), o.flaky.end(), h) != o.flaky.end(); };
        // a piece of the look (none of his own body has it too)
        auto look_piece = [&](uint32_t h) { return !ol_clothing(h) && contains(o.items, h) && !contains(o.own, h); };
        // the look's pieces he shows now (not all of a person's pieces can be read back off him)
        auto learn = [&]() {
            if (o.shown_model != o.model)
                o.shown_best.clear();
            o.shown.clear(), o.shown_model = o.model, o.drop_seen.clear();
            for (const auto& i : cur)
                if (look_piece(i.h) && !flaky(i.h))
                    o.shown.push_back(i.h);
            if (!back && o.shown.size() > o.shown_best.size())
                o.shown_best = o.shown;
        };
        // the same pieces, but for his clothes, the flaky ones, his wardrobe set's (the keeper's: wear_ui.inc) and
        // those of his own the game puts on him whatever he wears (kept: one coming back later than the look's fresh
        // picture, after a re-dress by the game, was "his pieces changed" - the whole look on again each time).
        // Also every piece in a kind the set picks or takes off: what the game shows for a picked piece is not always
        // that piece (12-10, a woman's look on him in the editor: nails "90s Neutral" showed as four other pieces and
        // took the look's own nails off - "his pieces changed", and the whole look went on again with every pick: the
        // person's body controls written anew, tattoos and face colour gone for a moment).
        auto set_biz = [&](uint32_t h) { return wd_main_set_piece(h, o.who) || wd_main_set_kind(h, o.who); };
        auto same = [&](const std::vector<Item>& a, const std::vector<Item>& b) {
            std::vector<uint32_t> x, y;
            for (const auto& i : a)
                if (!ol_clothing(i.h) && !flaky(i.h) && !set_biz(i.h) && !kept(i.h))
                    x.push_back(i.h);
            for (const auto& i : b)
                if (!ol_clothing(i.h) && !flaky(i.h) && !set_biz(i.h) && !kept(i.h))
                    y.push_back(i.h);
            std::sort(x.begin(), x.end());
            std::sort(y.begin(), y.end());
            return x == y;
        };
        if (o.fresh) {  // the look just went on: what he shows now is the look as the game keeps it
            o.fresh = false;
            o.settled = cur;
            // his own pieces the game keeps on him even right after the put-on (or puts back at once, as in bed) are
            // not fought over: they count again after the next load, or 20 s on
            o.stays.clear(), o.stays_at = g_now;
            for (const auto& i : o.own)
                if (own_on(i.h) && !kept(i.h))
                    o.stays.push_back(i.h);
            std::string which;  // (for the log: the first few)
            for (size_t i = 0; i < o.stays.size() && i < 6; ++i) {
                char b[16];
                snprintf(b, sizeof b, " %08x", o.stays[i]);
                which += b;
            }
            // A piece of his own that is on him right after the look went on again for it alone, with all of the look
            // there too, is one the game puts on him whatever he is dressed in (12-10, Jason's 32270447 under the look
            // of Zeek: "his own pieces are back on him" every 22 s, 289 times in one afternoon - each time the whole
            // look, the person's body controls and his wardrobe set put on anew, for nothing: the piece was on again
            // two seconds later). Not counted until the next load; a few at most - many of his own at once is the game
            // putting his own look back (bed), and that is tried again as before.
            // Only where the look has no piece of its own: not every piece of a look reads back off him, so "all of the
            // look there" does not see a head or hair of the look that did not go on - one of his own in such a place
            // is the look not on in full there, and is tried again as before (second review, finding 4). Three times
            // in a row with the same pieces back is the game's doing all the same: kept then, and said so.
            // A piece of the look whose place is not known (people's pieces the game has not in memory now) and that is
            // not on him counts as one that may sit there; and the three times are counted over put-ons made for other
            // reasons in between - only other pieces back, or none, start the count anew (third review, finding 4).
            bool again = false;
            if (!o.stays.empty() && o.stays.size() <= 3 && o.stays == o.again_own && !o.shown.empty() && o.shown_model == o.model) {
                bool all = true;  // the look's own pieces he showed before are all on him
                for (uint32_t h : o.shown)
                    all = all && (flaky(h) || !contains(want0, h) || contains(cur, h));
                if (all) {
                    int clash = 0;
                    std::string where;  // (for the log)
                    for (uint32_t h : o.stays) {
                        const auto pl = wd_places(h);
                        bool taken = false;
                        for (const auto& x : o.items) {
                            if (taken || x.h == h || !look_piece(x.h))
                                continue;
                            const auto xp = wd_places(x.h);
                            taken = xp.empty() ? !contains(cur, x.h) : wd_share_place(xp, pl);
                        }
                        clash += pl.empty() || taken;
                        char b[72];
                        snprintf(b, sizeof b, " %08x in place %08x%s", h, wd_slot(h), pl.empty() ? " (not known)" : taken ? " (the look has a piece of its own there)" : "");
                        where += b;
                    }
                    again = clash > 0;
                    if (clash && o.stays != o.clash_own)
                        o.again_clash = 0, o.clash_own = o.stays;  // other pieces than the last count's
                    if (clash && ++o.again_clash < 3)
                        logf("whole look: %zu of his own pieces are on him again right after the look went on again for them alone -%s: the look is tried again (%d of 3)",
                             o.stays.size(), where.c_str(), o.again_clash);
                    else {
                        o.kept.insert(o.kept.end(), o.stays.begin(), o.stays.end());
                        logf("whole look: %zu of his own pieces are on him again right after the look went on again for them alone, with all of the look there - the game puts them on him itself: not counted until the next load:%s%s",
                             o.stays.size(), where.c_str(), clash ? " - three times in a row" : "");
                        o.stays.clear();
                        again = false, o.again_clash = 0, o.clash_own.clear();  // settled: the next count is a new one
                    }
                }
            }
            if (!again && o.stays != o.clash_own)  // none of them back, or other pieces: the count starts anew
                o.again_clash = 0, o.clash_own.clear();
            o.again_own.clear();
            if (!o.stays.empty())
                logf("whole look: %zu of his own pieces are still on him right after the look went on - left to the game for 20 s or until the next load:%s", o.stays.size(), which.c_str());
            learn();
            return;
        }
        if (o.shown_model != o.model && !back) {  // the look was on since an earlier start: learnt now, if it shows
            learn();
            if (!o.shown.empty() && o.settled.empty()) {
                o.settled = cur;
                return;
            }
        }
        // A piece of the look that came on by itself is one the game shows and drops on its own (12-09: two of Cal's
        // pieces came and went every few seconds, and the look was put on again each time): not counted from now on.
        // Only against a real picture of him (a kick leaves a placeholder; a switch of body leaves none), and a few at
        // a time: many pieces of the look at once is the look itself going on (12-09: 21 marked at an editor close).
        const bool real_settled = o.settled.size() > 1 || (o.settled.size() == 1 && o.settled[0].h != 1u);
        if (!back && real_settled) {
            std::vector<uint32_t> came;
            for (const auto& i : cur)
                if (look_piece(i.h) && !contains(o.settled, i.h) && !flaky(i.h))
                    came.push_back(i.h);
            if (!came.empty() && came.size() <= 3)
                for (uint32_t h : came) {
                    o.flaky.push_back(h);
                    logf("whole look: piece %08x of the look came on by itself - the game shows and drops it on its own: not counted until the next load", h);
                }
        }
        // A piece of the look gone by itself: counted once each time it goes; a second time makes it flaky too.
        if (!back)
            for (uint32_t h : o.shown) {
                const bool off = !flaky(h) && contains(want0, h) && !contains(cur, h);
                const auto it = std::find(o.drop_seen.begin(), o.drop_seen.end(), h);
                if (off && it == o.drop_seen.end()) {
                    o.drop_seen.push_back(h);
                    if (++o.drops[h] >= 2) {
                        o.flaky.push_back(h);
                        logf("whole look: piece %08x of the look went off by itself a second time - not counted until the next load", h);
                    }
                } else if (!off && it != o.drop_seen.end())
                    o.drop_seen.erase(it);
            }
        // The look's own pieces that showed on him: one of them gone is the look gone too. Only those the look still
        // asks for (his wardrobe set may have taken a place, as hair does).
        size_t gone = back;
        for (uint32_t h : o.shown)
            gone += !flaky(h) && contains(want0, h) && !contains(cur, h) && !wd_main_set_kind(h, o.who);
        // A look of the other sex: its person's clothes belong to it. His own clothes on him with it (the look was on
        // before this build, or the game's wardrobe, a shop or a cut dressed him) are put right like the look itself -
        // three times between loads at most (a piece the body never shows must not keep him changing).
        // Not what his wardrobe set has there (set_biz): a picked piece is a kit, and the body is read to wear the kit's
        // own parts, not the piece asked for (12-10: pants picked in the editor counted as "his own clothes", and the
        // whole look went on again over the pick). A kind the set picks is the wardrobe keeper's to put right.
        {
            static uint32_t cloth_load = 0;
            static uint64_t cloth_for = 0;
            static int cloth_tries = 0;
            if (cloth_load != g_load_over_gen || cloth_for != o.model)
                cloth_load = g_load_over_gen, cloth_for = o.model, cloth_tries = 0;
            // Not while the wardrobe is at it: the piece of a kind just given back, or of a try-on that ended, is still
            // on him for a moment, and the wardrobe's own put-on takes it off (wear_ui.inc: wd_cross_left). Asked on
            // every pass - that is how it notes when the set last changed.
            const bool at_work = wd_at_work();
            if (!gone && ol_cross() && !g_ol_bare && cloth_tries < 3 && !at_work) {
                const auto& theirs = person_cloth(o.model);
                size_t his = 0;
                std::string which;  // (for the log: the first few)
                for (const auto& i : cur)
                    if (ol_clothing(i.h) && !contains(want0, i.h) && !set_biz(i.h) && !theirs.empty() && his++ < 6) {
                        char b[16];
                        snprintf(b, sizeof b, " %08x", i.h);
                        which += b;
                    }
                if (his) {
                    ++cloth_tries;
                    gone += his;
                    logf("whole look: %zu pieces of his own clothes are on him with the look of %s, a person of the other sex - the look goes on again with that person's clothes (%d of 3):%s", his,
                         o.label.c_str(), cloth_tries, which.c_str());
                }
            }
        }
        if (!gone) {
            if (o.settled.empty()) {
                o.settled = cur;
                return;
            }
            if (same(cur, o.settled)) {
                if (g_now - o.at > 10)
                    o.tries = 0, o.said_wait = false;
                return;
            }
            if (same(cur, want0)) {
                o.settled = cur;
                return;
            }
        }
        // Never left off for good (12-09: four changes in a row while he slept, and he stayed himself): after four
        // quick tries it is put on again at longer and longer gaps, at most every 30 s, until it holds.
        if (o.tries >= 4) {
            const double gap = std::min(30.0, 5.0 * static_cast<double>(1 << std::min(o.tries - 4, 3)));
            if (g_now - o.at < gap) {
                if (!o.said_wait)
                    o.said_wait = true, logf("whole look: the game keeps changing his pieces back - the look goes on again every %.0f s until it holds", gap);
                return;
            }
        }
        if (o.kill)
            return;  // the last hidden copy is not deleted yet: wait for that first
        ++o.tries;
        // put on again for pieces of his own alone (nothing of the look gone, no clothes of his): if the same pieces are
        // on him right after, the game keeps them (see where the look is fresh)
        o.again_own.clear();
        if (back && gone == back)
            for (const auto& i : o.own)
                if (own_on(i.h) && !kept(i.h))
                    o.again_own.push_back(i.h);
        std::string diff;  // what changed against what he showed after the look went on (not his clothes)
        {
            int n = 0;
            for (const auto& i : cur)
                if (!ol_clothing(i.h) && !contains(o.settled, i.h) && n++ < 8) {
                    char b[16];
                    snprintf(b, sizeof b, " +%08x", i.h);
                    diff += b;
                }
            for (const auto& i : o.settled)
                if (!ol_clothing(i.h) && !contains(cur, i.h) && n++ < 16) {
                    char b[16];
                    snprintf(b, sizeof b, " -%08x", i.h);
                    diff += b;
                }
        }
        logf("whole look: %s - putting the look of %s on again (%d);%s", back ? "his own pieces are back on him" : gone ? "pieces of the look are gone from him" : "his pieces changed", o.label.c_str(), o.tries,
             diff.empty() ? " nothing else changed" : diff.c_str());
        // From the start, with the person (or a hidden copy) there again: their pieces are refused by the game
        // when nobody of that model exists (log 12-08 02:17, Abe Gonzales: 3 pieces refused on every retry).
        o.was_on = true;
        o.st = OlState::Find;
        o.t0 = o.at = g_now;
        o.next = 0;
        o.settle = 0;
        o.last_cap.clear();
        // owner 12-10 16:04 "did it just randomly add a hat to me": every close of the editor put Kenton Rees' look on
        // again from a NEW hidden copy, which the game dresses afresh each time (57, 59, 58, 56 items) - one came with
        // an orange beanie. The person's record goes on (their model and outfit asked for, no hidden copy), so the look
        // stays the one he had; only a person with no record yet (or whose pieces do not load) is read again.
        o.read_only = false, o.cached = false;
        if (ol_try_cached(o.model))
            logf("whole look: %s - their record goes on again (no hidden copy, the same pieces as before)", o.label.c_str());
        return;
    }
    case OlState::Cached: {
        const bool in = model_outfit_loaded(o.mid, o.oid);
        if (!in) {
            if (g_now - o.t0 > 8) {
                logf("whole look: their model and outfit did not load in 8 s - reading the person from a hidden copy instead");
                ol_uncache();
            }
            return;
        }
        if (!ol_hold_make()) {
            ol_uncache();
            return;
        }
        logf("whole look: their model and outfit are in memory after %.2f s", g_now - o.t0);
        o.st = OlState::Hold;
        o.at = g_now;
        return;
    }
    default:
        return;
    }
}
// Unload: nothing of ours is left behind in the world; the look he wears stays (it is saved and held again).
void ol_shutdown()
{
    if (g_ol.src.valid() && g_ol.ours && ol_in_copy_script())
        delete_ped_checked(g_ol.src);
    ol_drop(g_ol.coll);
    ol_drop(g_ol.hold);
    ol_reset(0);
}

