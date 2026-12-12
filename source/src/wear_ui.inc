// ------------------------------------------------------------------------------------------------
// The wardrobe in the editor and in the world (wear.inc: the catalog, the sets, how a set is laid over a body).
//   pages:   hair and beard, makeup and nails, tattoos, clothes, jewellery and accessories (wd_build, wd_press)
//   copy:    what is picked goes onto the editor's copy at once, inside the copy's own script (wd_copy_tick)
//   keeper:  the played Lucia or Jason wears their set in every look, through the story; what the game itself puts
//            on in a shop or a barber's chair is taken into the set (wd_keep_tick)
//   people:  a person's set goes onto every person of that model in the world (npc_world_tick)
// ------------------------------------------------------------------------------------------------
// dressgate.inc: the set as it goes on now (kinds giving way to the game's own choices left out), a pick's baseline,
// whether the gate sees the game's own outfits for a character
const WearSet& gt_main_set(uint32_t who);
std::string gt_diff(const std::vector<Item>& from, const std::vector<Item>& to);  // dressgate.inc
void gt_note_pick(WearSet& w, int k, uint32_t who);
bool gt_active(uint32_t who);
void su_prev_back(const char* why);  // creator.inc (shop-ui try-on)
int g_wd_sel[WD_NPAGES] = {31, 36, 38, 0, 17};  // the kind shown on each page
uint32_t g_wd_gen = 1;                           // one more with every change: the copy and the played one follow
std::vector<Item> g_wd_seen;                     // what the one in the editor wears now (the "on now" marks)
WearSet& wd_cur() { return g_pe.on ? g_pe.wear : g_wear; }
std::string wd_who() { return g_pe.on ? g_pe.label : !cc_other() ? "Lucia" : g_cc_who == PERSCHAR_JASON ? "Jason" : "This character"; }
std::string wd_lower(std::string s)
{
    for (auto& ch : s)
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}
// the body in the editor: 1 a woman's, 2 a man's, 0 not known (everything is offered)
int wd_body_sex()
{
    if (g_pe.on)
        return g_pe.sex;  // a look on them is of the same sex (the look list keeps to it)
    const int look = cc_look_now();
    if (look >= 0)
        return cc_sex(g_people[look].first, cc_tag(g_people[look].first));
    return g_cc_who == PERSCHAR_JASON ? 2 : !cc_other() ? 1 : 0;
}
// "Everything, both sexes" on the wardrobe pages: also the pieces made for the other sex's body (a beard on a woman, a
// dress on a man). They are put on like any other piece; how they sit is the game's doing.
bool g_wd_all = false;
bool g_wd_keep_search = false;  // shop-ui: the next change of kind keeps what was typed (a search's jump to another kind)
int wd_ui_sex() { return g_wd_all ? 0 : wd_body_sex(); }
// a kind's pieces, by name (made once)
const std::vector<uint16_t>& wd_kind_list(int k)
{
    static std::vector<std::vector<uint16_t>> by;
    if (by.empty()) {
        by.resize(WD_N);
        for (size_t i = 0; i < std::size(wd::PIECES); ++i)
            if (wd::PIECES[i].cat < WD_N)
                by[wd::PIECES[i].cat].push_back(static_cast<uint16_t>(i));
        for (auto& v : by)
            std::stable_sort(v.begin(), v.end(), [](uint16_t a, uint16_t b) { return wd_label(wd::PIECES[a]) < wd_label(wd::PIECES[b]); });
    }
    static const std::vector<uint16_t> none;
    return k >= 0 && k < WD_N ? by[k] : none;
}
const std::string& wd_label_lower(size_t i)
{
    static std::vector<std::string> low;
    if (low.empty()) {
        low.resize(std::size(wd::PIECES));
        for (size_t j = 0; j < low.size(); ++j)
            low[j] = wd_lower(wd_label(wd::PIECES[j]));
    }
    return low[i];
}
// ---- People's own pieces (wear.inc): the list, made once the places of the game's pieces are known.
// one of a kind, for "<Person>'s hair"
const char* const WD_ONE[] = {"top", "shirt", "sweatshirt", "hoodie", "jacket", "vest", "bra", "bodysuit", "dress", "coverall",
                              "pants", "shorts", "skirt", "bikini bottom", "leggings", "shoes", "socks", "hat", "helmet", "mask",
                              "glasses", "headphones", "necklace", "watch", "bracelet", "ring", "gloves", "bag", "armor", "outfit",
                              "piece", "hair", "hair colour", "beard", "beard colour", "eyebrows", "makeup", "nails", "tattoo", "piercing",
                              "grills", "chest hair", "piece"};
static_assert(std::size(WD_ONE) == std::size(wd::CATS), "a name for one of every kind");
void wd_extra_build()
{
    if (g_wd_extra_done || g_wd_kind_slots.empty() || g_people.empty())
        return;
    g_wd_extra_done = true;
    const double t0 = wd_ms();
    std::unordered_map<uint64_t, int> person;  // the people of the list, by model
    for (size_t i = 0; i < g_people.size(); ++i)
        if (const uint64_t m = vise::game::model_hash64(g_people[i].first.c_str()))
            person.emplace(m, static_cast<int>(i));
    // the places of heads, bodies and skin: a piece no table knows is never offered from there, whatever kind shares the place
    std::unordered_set<uint32_t> body_places;
    auto note = [&](const uint32_t* b, const uint32_t* e) {
        for (; b != e; ++b)
            if (const uint32_t sl = wd_slot(*b))
                body_places.insert(sl);
    };
    note(std::begin(zt::HEADS), std::end(zt::HEADS));
    note(std::begin(zt::BODY_UPPER), std::end(zt::BODY_UPPER));
    note(std::begin(zt::BODY_LOWER), std::end(zt::BODY_LOWER));
    note(std::begin(zt::PUBIC), std::end(zt::PUBIC));
    note(std::begin(zt::BARE_LAYERS), std::end(zt::BARE_LAYERS));
    auto add = [&](uint32_t h, uint32_t v, uint64_t model, int kind, uint8_t sex, std::string label) {
        WdExtra x;
        x.h = h, x.v = v, x.kind = kind, x.sex = sex, x.model = model;
        x.low = wd_lower(label);
        x.label = std::move(label);
        g_wd_extra_of.emplace(h, static_cast<uint32_t>(g_wd_extra.size()));
        g_wd_extra.push_back(std::move(x));
    };
    // Lucia's own hair: on her with someone's look, on Jason, on a person. Its owner is the model the game plays her
    // with (6b13..., the same its barber-shop copy has) - not g_lucia_model, the hash of the name "player_lucia": the
    // game refuses a request for that one (seen live 12-10: "model a6b910d64a400959 ... is kept in memory=0", and the
    // hair went on only after the 9 s the set waits for an owner).
    add(WD_LUCIA_HAIR, WD_BASE, 0x6B13B6B43F959856ull, 31, 2, "Lucia's own hair");
    size_t no_kind = 0, not_listed = 0, body = 0;
    for (const auto& p : pp::PIECES) {
        const uint64_t m = p.owner < std::size(pp::MODELS) ? pp::MODELS[p.owner] : 0;
        const auto it = person.find(m);
        if (it == person.end() || !model_adult(m) || model_child(m)) {  // an adult of the list, or not at all
            ++not_listed;
            continue;
        }
        if (wd_find(p.h) || g_wd_item_piece.count(p.h) || g_wd_extra_of.count(p.h))
            continue;  // the catalog's own, or a part of one of its pieces
        const bool known = is_wearable(p.h) || appear_sub(p.h) >= 0;
        if (in(zt::CHILD_ITEMS, p.h) || in(zt::HEADS, p.h) || is_body_mesh(p.h) || in(zt::BARE_LAYERS, p.h) || in(zt::PUBIC, p.h) ||
            (!known && body_places.count(wd_slot(p.h)))) {
            ++body;
            continue;
        }
        const int k = wd_kind_of(p.h);
        if (k < 0 || k >= WD_N) {
            ++no_kind;
            continue;
        }
        const std::string& name = g_people[static_cast<size_t>(it->second)].first;
        const int sx = cc_sex(name, cc_tag(name));  // 1 woman, 2 man
        add(p.h, p.v, m, k, sx == 1 ? 2 : sx == 2 ? 1 : 0, g_people[static_cast<size_t>(it->second)].second + "'s " + WD_ONE[k]);
    }
    g_wd_extra_kind.assign(WD_N, {});
    for (size_t i = 0; i < g_wd_extra.size(); ++i)
        g_wd_extra_kind[static_cast<size_t>(g_wd_extra[i].kind)].push_back(static_cast<uint32_t>(i));
    for (auto& v : g_wd_extra_kind)
        std::stable_sort(v.begin(), v.end(), [](uint32_t a, uint32_t b) { return g_wd_extra[a].label < g_wd_extra[b].label; });
    std::string l;
    for (int k = 0; k < WD_N; ++k)
        if (!g_wd_extra_kind[static_cast<size_t>(k)].empty())
            l += std::string(" ") + WD_SHORT[k] + " " + std::to_string(g_wd_extra_kind[static_cast<size_t>(k)].size()) + ",";
    logf("wardrobe: %zu of people's own pieces offered besides the catalog (%zu of the %zu read have no kind of the wardrobe's, %zu are of people not on the list, %zu sit in a head's or body's place; %.0f ms) -%s",
         g_wd_extra.size(), no_kind, std::size(pp::PIECES), not_listed, body, wd_ms() - t0, l.c_str());
}
// ---- lookfilter: which of a person's pieces go on with their whole look (12-11, owner: "Surprise me" put a woman's look
// on Lucia and she came with a goatee line and a chin tuft). A look carried EVERY piece of its person that is not
// clothing, also pieces that are in none of the tables - an unnamed person of the street is made anew each time, with
// pieces nobody read before. Now a piece of theirs goes on only when it is known:
//  - a head, body or skin piece of the tables, or an appearance piece (hair, brows, makeup ...);
//  - a piece of the catalog (or a part of one), or one of the people's own (people_pieces.inc);
//  - a piece whose kind its place tells (hair, hair colour, makeup, tattoos, piercings ...);
//  - a piece in a place of the body's own: where the tables' heads, bodies and skin layers sit, and the places nearly
//    every one of the 377 people read has a piece in (LOOK_BODY_PLACES; no table lists those pieces).
// Facial and chest hair never go onto a woman's body with a look. The rest stays off and is written down (piece@place).
// modmee.ini: look_unknown=1 - every piece goes on, as before; look_keep= / look_drop= - pieces or places (hex), one by one.
constexpr uint32_t LOOK_BODY_PLACES[] = {
    0xEA24B45Eu,               // one of their own each (376 of the 377 people read)
    0xF87BA513u,               // everybody (2 pieces among all of them)
    0x2B7F9BC8u,               // 318 of 377
    0x96EDAE5Cu,               // teeth
    0x7C50AD43u, 0xBC5D1108u,  // eyebrows, their colour
    0x83A664E7u, 0xBB5A1E47u,  // eyelashes, their colour
    0x864B03AEu, 0x83BC550Au,  // hair, its colour
};
// ---- #6 freckles and moles (issue #6, the Body page's "Freckles and moles" rows): skin layers of a look's person, by the
// game's own place names (joaat checked; HANDOVER-issues-b.md "#6"): each is a piece with NO mesh, material or texture
// of its own, one overlay preset - leaving one off leaves no hole. 154 of the 377 people read wear at least one; Lucia's
// own three marks sit in other places (what they draw is not known) and are not touched.
// Three zones (the Body page's three rows): 1 face, 2 upper body, 4 legs. By place where the game has the piece in
// memory (wd_slot), else by the pieces read from the people (modmee_places.txt; five of them worn by nobody read).
struct MarkPlace {
    uint32_t place;
    int zone;
};
constexpr MarkPlace MARK_PLACES[] = {
    {0x9DCAFACAu, 1}, {0x977963DFu, 1},                                      // pigment_moles_head, pigment_freckles_head
    {0x42C0027Au, 2}, {0xE52CCFE4u, 2}, {0x6B8CCA4Bu, 2}, {0x9A87FA45u, 2},  // combo_body, pigment_moles/_freckles/_liverspots_body
    {0xD9FD195Au, 4}, {0x5C4266FAu, 4},                                      // pigment_moles_legs, pigment_freckles_legs
};
struct MarkPiece {
    uint32_t h;
    int zone;
};
constexpr MarkPiece MARK_PIECES[] = {  // sorted by h
    {0x09027764U, 1}, {0x0AEBFB2BU, 1}, {0x0F88046FU, 1}, {0x1E4A1393U, 1}, {0x20807E05U, 2}, {0x263CB2F9U, 2},
    {0x2D21998AU, 2}, {0x2DF84143U, 1}, {0x300DB716U, 1}, {0x301965E1U, 4}, {0x3036B76CU, 1}, {0x335C8927U, 2},
    {0x361A228FU, 2}, {0x3ABDDADAU, 1}, {0x468DCA1FU, 2}, {0x4A4579E9U, 1}, {0x4F020483U, 2}, {0x62EC9FBDU, 4},
    {0x66CEA497U, 1}, {0x70A73B32U, 4}, {0x7418E26EU, 2}, {0x757427EBU, 2}, {0x7969C9CDU, 1}, {0x81F1144CU, 1},
    {0x85DE0416U, 2}, {0x8989F992U, 2}, {0x8DCE80F3U, 2}, {0x937A0C4DU, 1}, {0x979AB39EU, 2}, {0xA0C8A80FU, 2},
    {0xA4FCAF4FU, 2}, {0xAA5B83D0U, 4}, {0xAAE1D9D4U, 2}, {0xAD93E849U, 1}, {0xB54E447FU, 4}, {0xBB2A5BAAU, 2},
    {0xBBF9A5A9U, 2}, {0xBCA47D59U, 2}, {0xBD186AF0U, 1}, {0xBD9561A8U, 2}, {0xC06F6634U, 2}, {0xC4F5EF39U, 2},
    {0xC8446963U, 4}, {0xC8BE9E9EU, 1}, {0xCB00A322U, 1}, {0xCDF35307U, 1}, {0xD0AC86ADU, 1}, {0xD455A43AU, 2},
    {0xD73893D1U, 1}, {0xD871D95BU, 2}, {0xDF6717A8U, 4}, {0xE04DC647U, 4}, {0xE2BC027DU, 2}, {0xEC7FBE5FU, 1},
    {0xF4E5A6D0U, 2}, {0xFC0A4F10U, 1},
};
int skin_mark(uint32_t h)  // 0: not a skin mark; else its zone bit (1 face, 2 upper body, 4 legs)
{
    const auto e = std::end(MARK_PIECES);
    const auto it = std::lower_bound(std::begin(MARK_PIECES), e, h, [](const MarkPiece& p, uint32_t x) { return p.h < x; });
    if (it != e && it->h == h)
        return it->zone;
    const uint32_t sl = wd_slot(h);
    if (sl)
        for (const auto& p : MARK_PLACES)
            if (p.place == sl)
                return p.zone;
    return 0;
}
bool look_places_known() { return g_wd_slots_done; }
bool look_pp_has(uint32_t h)
{
    const auto e = std::end(pp::PIECES);
    const auto it = std::lower_bound(std::begin(pp::PIECES), e, h, [](const pp::Piece& p, uint32_t x) { return p.h < x; });
    return it != e && it->h == h;
}
bool look_body_place(uint32_t sl)
{
    static std::unordered_set<uint32_t> places;
    if (places.empty()) {
        auto note = [&](const uint32_t* b, const uint32_t* e) {
            for (; b != e; ++b)
                if (const uint32_t p = wd_slot(*b))
                    places.insert(p);
        };
        note(std::begin(zt::HEADS), std::end(zt::HEADS));
        note(std::begin(zt::BODY_UPPER), std::end(zt::BODY_UPPER));
        note(std::begin(zt::BODY_LOWER), std::end(zt::BODY_LOWER));
        note(std::begin(zt::PUBIC), std::end(zt::PUBIC));
        note(std::begin(zt::BARE_LAYERS), std::end(zt::BARE_LAYERS));
        for (uint32_t p : LOOK_BODY_PLACES)
            places.insert(p);
    }
    return sl && places.count(sl);
}
// 0: the piece goes on with the look. 1: no table knows it and it sits in no place of the body's own. 2: facial or chest
// hair, and the look ends on a woman's body. 3: modmee.ini look_drop.
int look_off(uint32_t h, bool woman)
{
    const uint32_t sl = wd_slot(h);
    if (g_cfg.look_keep.count(h) || (sl && g_cfg.look_keep.count(sl)))
        return 0;
    if (g_cfg.look_drop.count(h) || (sl && g_cfg.look_drop.count(sl)))
        return 3;
    if (g_cfg.look_unknown)
        return 0;
    const int sub = appear_sub(h), k = wd_kind_of(h);
    if (woman && (k == 33 || k == 41 || (sub >= 3 && sub <= 6) || sub == 26 || sub == 27))
        return 2;
    if (is_known_identity(h) || k >= 0 || wd_piece_of_item(h) || look_pp_has(h))
        return 0;
    if (!g_wd_slots_done)
        return 0;  // the places are not read yet (the first seconds after a start): judged again once they are
    // 12-11 (owner 15:01, "are eyes bugged": a Surprise man came with EMPTY eye sockets): an unnamed person of the street
    // had 6 pieces whose place could not be read (place 0: none of the read places knows them) - his eyes among them -
    // and all 6 were left off. A piece whose place is not known is never left off (facial and chest hair on a woman's
    // body still are, above): only a piece in a known place that is none of the body's own is.
    if (!sl)
        return 0;
    return look_body_place(sl) ? 0 : 1;
}
// The owners of people's own pieces in a set: their models with their outfits stay in memory while the set is worn (the
// game takes a person's piece only then; let go 30 s after the last call). 0: one is still coming in - wait; else 2.
// Also the owners of what a kind given back puts on again (`was`: a piece of an earlier look can be a person's own).
int wd_hold_set(const WearSet& w)
{
    // One wait of 9 s at most for an owner (hold_outfit says "wait" for 8 s after every new request, and asks anew
    // every 15 s for one that does not come in: a set would be held back for half of all time). After that the set
    // goes on; a piece the game then refuses is left out for a while (wd_extra_refused). The wait starts anew once the
    // owner was not asked for in 30 s (its hold is let go by then: it has to come in again).
    int r = 2;
    auto piece = [&r](const Item& i, bool picked) {
        const WdExtra* x = wd_extra(i.h);
        if (!x) {
            // not built yet (the list of people's pieces comes some seconds after a start): a piece that is not
            // the catalog's is one of them - waited for, in the first minute only
            if (picked && !g_wd_extra_done && g_now < 60.0 && !wd_find(i.h))
                r = 0;
            return;
        }
        if (!x->model)
            return;
        WdOwner& ow = g_wd_owner[x->model];
        if (g_now - ow.last > 30.0)
            ow.since = g_now, ow.in = false;
        ow.last = g_now;
        const int h = hold_outfit(x->model);
        if (h == 2) {
            if (!ow.in)
                ow.in = true, wd_owner_in(x->model);
            return;
        }
        ow.in = false;
        if (h == 0 && g_now - ow.since < 9.0)
            r = 0;
    };
    for (const auto& [k, v] : w.kinds)
        for (const auto& i : v)
            piece(i, true);
    for (const auto& [k, v] : w.was)
        if (!w.has(k))
            for (const auto& i : v)
                piece(i, false);
    return r;
}
// a piece of a look that is on now: Jason's whole look, the look on Lucia (people keep no "worn before": no rule asks for theirs)
bool wd_look_piece(uint32_t h)
{
    if (g_ol.st != OlState::Off && contains(g_ol.items, h))
        return true;
    return g_cfg.enabled && contains(g_src_items, h);
}
// the kinds of a page that have pieces for this body
std::vector<int> wd_page_kinds(int page, int sex)
{
    std::vector<int> out;
    if (page < 0 || page >= WD_NPAGES)
        return out;
    for (int k : WD_PAGES[page].kinds)
        for (uint16_t i : wd_kind_list(k))
            if (wd_fits(wd::PIECES[i], sex) && wd_usable(wd::PIECES[i])) {
                out.push_back(k);
                break;
            }
    return out;
}
// A main character's look machine (Jason's whole look, Lucia's look): its list with the wardrobe set laid over it, so
// it never takes the set off again. The set is the one in the editor's file (g_cc_who): the played one's, except
// while the editor works on the other one.
std::vector<Item> wd_on_main(std::vector<Item> w, uint32_t who, bool bare)
{
    const uint32_t mine = g_cc_who ? g_cc_who : PERSCHAR_LUCIA;
    if (!who || who != mine || g_wear.empty())
        return w;
    return wd_merge(w, gt_main_set(who), bare);  // the kinds in which the game shows a new choice of its own give way
}

// A worn piece in one of the kinds the wardrobe set of a main character picks or takes off: the wardrobe keeper's
// business as well. What the game shows for a picked piece is not always that piece - a hair colour shows as the tinted
// hair pieces - and her look machine dressed her again and again to take those off (12-10, log: "stays on" five pieces
// after "Blonde Balayage" was picked; the keeper already knows such a piece as one the body "does not show").
bool wd_main_set_kind(uint32_t h, uint32_t who)
{
    const uint32_t mine = g_cc_who ? g_cc_who : PERSCHAR_LUCIA;
    if (!who || who != mine || g_wear.empty())
        return false;
    for (const auto& [k, v] : g_wear.kinds)
        if (wd_in_kind(k, h))
            return true;
    return false;
}
// a piece of the wardrobe set laid over a main character's look (wd_on_main): his look machine leaves those to the
// keeper (some never read back off a body, as tattoos: his look was put on again for them)
bool wd_main_set_piece(uint32_t h, uint32_t who)
{
    const uint32_t mine = g_cc_who ? g_cc_who : PERSCHAR_LUCIA;
    if (!who || who != mine || g_wear.empty())
        return false;
    for (const auto& [k, v] : g_wear.kinds)
        if (wd_item_in(v, h))
            return true;
    for (const auto& [k, v] : g_wear.was)
        if (wd_item_in(v, h))
            return true;
    return false;
}

// Any colour (haircol.inc): on the hair colour kind for the hair, on the beard colour and the eyebrow kind for beard,
// eyebrows and chest hair. Lucia and Jason only (a person of the world keeps the game's colours).
std::string su_hc_recent_text(int t);  // ui1.inc
int hc_kind_target(int k) { return k == 32 ? 0 : k == 34 || k == 35 ? 1 : -1; }
bool hc_kind_on(int k) { return !g_pe.on && hc_kind_target(k) >= 0 && g_cc_hair.t[hc_kind_target(k)].on; }
// B2 (owner 12-11 06:48, "for hair and beard color I only want the color wheel"): the hair colour and the beard colour
// pages are the colour wheel and nothing else - no list switch (the wheel turns any colour on by itself), no colour cards,
// no search, no presets, sliders or tips (their code stays, they are not shown). The eyebrows keep their shapes; their
// colour is the same wheel. One way back: Home (the pad: A held), or the wheel's Default - any colour off, the game's own.
extern int g_hc_state;  // haircol_game.inc (below in the build)
bool hc_wheel_only(int k) { return !g_pe.on && (k == 32 || k == 34); }
void hc_rows(CcView& v, int k)
{
    const int t = hc_kind_target(k);
    if (t < 0 || g_pe.on)
        return;
    const HcCol& c = g_cc_hair.t[t];
    if (const char* note = hc_note(t)) {  // not on this game, or resting: said here
        cc_row(v, 4, note);
        if (g_hc_state < 0)
            return;  // (no wheel that does nothing)
    }
    cc_row(v, 4, std::string(t ? "Beard and eyebrow colour" : "Hair colour") + " - drag on the ring and the square", A_NONE, t, su_hc_recent_text(t));
    CcRow& r = v.rows.back();
    r.pic = 30;
    char b[48];
    snprintf(b, sizeof b, "%d,%d,%d,%d", c.h, c.s, c.v, c.on ? 1 : 0);
    r.var = b;  // the colour now and whether it is on (the wheel draws from it; the sliders are not on the page)
    if (g_cc.sel == static_cast<int>(v.rows.size()) - 1)  // while the wheel is chosen (12-11 15:05: a row like any other)
        v.keys = std::string("Left/Right: colour   Shift+Up/Down: brightness   Shift+Left/Right: strength   Home: the game's own colour   Up/Down or Tab: next row") +
                 (hc_wheel_only(k) ? "" : "   Enter: on to the shapes") + "   PgUp/PgDn page   Esc or F5 close";
    else if (hc_wheel_only(k))  // the page's other rows (Return to Defaults): no search, no list here
        v.keys = "Up/Down or Tab: choose   Left/Right: kinds   Enter: pick   PgUp/PgDn page   Esc or F5 close";
}
// Home on the wheel (or its Default): any colour off - the game's own colour. On the hair / beard colour pages a colour
// picked from the game's list before (the list is no longer shown) goes back to the original too.
void cr_default(int k);
void hc_wheel_default(int t, int k)
{
    if (t < 0 || t >= HC_N || g_pe.on)
        return;
    HcCol& x = g_cc_hair.t[t];
    const bool was = x.on;
    if (was) {
        cc_mark(A_HC_ON * 4096 + t + 1);
        x.on = false;
        cc_touch();
    }
    if (hc_wheel_only(k) && wd_cur().has(k))
        cr_default(k);
    else
        g_cc_note = std::string(t ? "Beard and eyebrows" : "The hair") + (was ? ": the game's own colour again (Undo goes back)." : ": the game's own colour already.");
    logf("ui2: colour wheel - %s: the game's own colour (any colour was %s)", t ? "beard and eyebrows" : "hair", was ? "on" : "off");
}

bool cr_default_on(const WearSet& w, int k);  // cat_reset.inc (ui2: a category's Default card)
std::string cr_default_word();
void cr_default(int k);
int g_su_col0 = 0;  // ui2: the grid column su_wd_cards starts at (after the None / Default cards)
void su_kind_counts(CcView& v, const std::vector<int>& kinds, int sex);  // ui1.inc
void su_wd_cards(CcView& v, int k, const std::vector<uint16_t>& rows, const std::vector<uint32_t>& xrows, size_t xn, const std::vector<Item>* picked);  // ui1.inc
std::vector<int> g_wd_strip_kinds;  // shop-ui: the wardrobe kinds of the strip, in its order (cc_publish fixes their marks during a try-on)
void cc_defaults_row(CcView& v);  // creator.inc: "Return to Defaults", the first row of every category page
void wd_build(CcView& v, int page)
{
    const WdPage& P = WD_PAGES[page];
    const int sex = wd_ui_sex();
    const auto kinds = wd_page_kinds(page, sex);
    const WearSet& w = wd_cur();
    const std::string who = wd_who();
    int& sel = g_wd_sel[page];
    if (!kinds.empty() && std::find(kinds.begin(), kinds.end(), sel) == kinds.end())
        sel = kinds.front();
    {  // another page or kind: what was typed for the last one goes (not when the search itself led there)
        static int last = -1;
        const int key = page * 100 + sel;
        if (last >= 0 && key != last && !g_wd_keep_search)
            g_cc.search.clear();
        g_wd_keep_search = false;
        last = key;
    }
    v.keys = "Type to search   Up/Down choose   Enter: put it on (again: take it off, for tattoos, makeup and jewellery)   Del: none   Home: default   PgUp/PgDn page   Esc or F5 close";
    cc_row(v, 2, cc_upper(P.tab) + " - " + cc_upper(who));
    cc_defaults_row(v);  // the kind in view goes back to their defaults (was "Give everything on this page back", at the bottom)
    const bool wheel = !kinds.empty() && hc_wheel_only(sel);  // B2: the hair / beard colour page is the colour wheel only
    if (!wheel) {
        // shop-ui: says how this kind works now - a try-on rack (rest on a piece, Enter keeps it) or a stack (Enter adds, again takes off)
        const bool stack = !kinds.empty() && wd_stack(sel);
        const std::string pick = std::string(kinds.size() > 1 ? "Pick a kind above (Left/Right). " : "") +
                                 (stack ? "Enter adds a piece, again takes it off." : "Rest on a piece to try it on, Enter keeps it.");
        if (g_pe.on)  // a person of the world: nothing stays until Save
            cc_row(v, 4, pick + " Save puts it on every " + g_pe.label + " in the world.");
        else
            cc_row(v, 4, pick + " It stays in every look and through the story; what you choose in a shop or at a barber's is kept too.");
    }
    if (!wheel)
        cc_row(v, 7, "Show pieces\x1f" "For this body|Both sexes", A_WD_ALL, 0, g_wd_all ? "01" : "10");
    if (g_wd_all && !wheel)
        cc_row(v, 4, "Pieces made for the other sex's body go on too. Some sit loosely or cut into the body, and a few do not show at all.");
    if (kinds.empty()) {
        cc_row(v, 4, "The game has nothing of this for " + who + "'s body.");
        v.rows.back().pic = 40;
        return;
    }
    if (page == 1 && wd_body_sex() == 2)  // shop-ui (12-10): said, not hidden - the owner may still want to try one
        cc_row(v, 4, "Makeup and nails are made for women: on a man's body they may not show.");
    if (!(page == 1 && wd_body_sex() == 2) && !wheel) {  // shop-ui (12-10): every page gets its "Surprise me" (makeup and nails show on no man's body)
        static const char* const what[] = {"random hair", "random makeup and nails", "random tattoos", "a random outfit", "random accessories"};
        cc_row(v, 0, "Surprise me", A_SURPRISE_WD, page, page >= 0 && page < 5 ? what[page] : "");
    }
    g_wd_strip_kinds.clear();
    if (kinds.size() > 1)  // shop-ui: the kinds are a strip under the tabs (Left/Right or a click); a picked kind has a mark
        for (size_t c = 0; c < kinds.size(); ++c) {
            g_wd_strip_kinds.push_back(kinds[c]);
            v.kinds.push_back(WD_SHORT[kinds[c]]);
            v.kind_changed.push_back(w.has(kinds[c]) || hc_kind_on(kinds[c]) ? 1 : 0);
            if (kinds[c] == sel)
                v.kind = static_cast<int>(c);
        }
    if (kinds.size() > 1)
        su_kind_counts(v, g_wd_strip_kinds, sex);  // ui1: the pieces of each kind, on its chip
    const int k = sel;
    const std::string kn = wd_lower(WD_SHORT[k]);
    hc_rows(v, k);  // any colour (hair colour, beard colour, eyebrows)
    if (wheel)
        return;  // B2: no list, no search, no cards (and no pictures) on the colour pages
    cc_row(v, 3, g_cc.search, A_SEARCH, 0, "Search " + kn + " - type a name or a colour");
    const bool decided = w.has(k), none = decided && w.kinds.at(k).empty();
    if (!g_pe.on) {  // (a person: their own is the Default card)
        // (12-10) With someone's look on, "<who>'s own" is what the look gives - that person's hair, not Lucia's: said so
        // ("doesn't let me use lucia hair at all": "Lucia's own hairstyle" gave the person's). Her own is the next row.
        const int look = k >= 31 ? cc_look_now() : -1;  // the kinds of a look: hair, beard, brows, make-up ...
        cc_row(v, 6, look >= 0 ? "The look's " + kn + " (" + g_people[static_cast<size_t>(look)].second + "'s)" : who + "'s own " + kn, A_WD_OWN, k,
               decided ? "" : "on now", !decided);
    }
    const std::string q = wd_lower(g_cc.search);
    // people's own pieces of this kind (wear.inc), after the catalog's - Lucia's own hair first of all
    std::vector<uint32_t> xrows;
    size_t xn = 0;
    const WdExtra* lucia_hair = k == 31 ? wd_extra(WD_LUCIA_HAIR) : nullptr;
    if (lucia_hair && (!wd_fits_sex(lucia_hair->sex, sex) || (!q.empty() && lucia_hair->low.find(q) == std::string::npos)))
        lucia_hair = nullptr;
    constexpr size_t CAP = 1200;  // 12-10 "make it nice": every list whole (the longest, tops of both sexes, has 1082); was 400
    std::vector<uint16_t> rows;
    size_t n = 0;
    for (uint16_t i : wd_kind_list(k)) {
        const wd::Piece& p = wd::PIECES[i];
        if (!wd_fits(p, sex) || !wd_usable(p) || (!q.empty() && wd_label_lower(i).find(q) == std::string::npos))
            continue;
        ++n;
        if (rows.size() < CAP)
            rows.push_back(i);
    }
    if (static_cast<size_t>(k) < g_wd_extra_kind.size())
        for (uint32_t xi : g_wd_extra_kind[static_cast<size_t>(k)]) {
            const WdExtra& x = g_wd_extra[xi];
            if (&x == lucia_hair || !wd_fits_sex(x.sex, sex) || (!q.empty() && x.low.find(q) == std::string::npos))
                continue;
            ++n, ++xn;
            if (rows.size() + xrows.size() < CAP)
                xrows.push_back(xi);
        }
    n += lucia_hair ? 1 : 0;
    char b[128];
    snprintf(b, sizeof b, "%zu %s%s", n, n == 1 ? "piece" : "pieces", n > CAP ? " - the first 1200 are shown: type to find the others" : "");
    cc_row(v, 2, b);
    // ui2 (12-11): None and Default, the first two cards of the category's grid (Del / Home on the keyboard; Undo / Redo)
    int col = 0;
    if (wd_can_none(k)) {
        cc_row(v, 6, "None", A_WD_NONE, k, none ? "on now" : "", none);
        CcRow& r = v.rows.back();
        r.pic = 50, r.gx = col++, r.tag = 1, r.wk = k, r.var = "All " + kn + " off";
    }
    {
        const bool d_on = cr_default_on(w, k);
        cc_row(v, 6, "Default", A_WD_DEFAULT, k, d_on ? "on now" : "", d_on);
        CcRow& r = v.rows.back();
        r.pic = col == 0 ? 50 : 52, r.gx = col++, r.tag = 2, r.wk = k, r.var = cr_default_word();
    }
    if (lucia_hair) {
        const bool on = decided ? wd_item_in(w.kinds.at(k), lucia_hair->h) : contains(g_wd_seen, lucia_hair->h);
        cc_row(v, 6, lucia_hair->label, A_WD_PIECE, WD_XARG + static_cast<int>(lucia_hair - g_wd_extra.data()), on ? "on now" : "", on);
        v.rows.back().pic = col == 0 ? 50 : 52, v.rows.back().gx = col, v.rows.back().key = lucia_hair->h, v.rows.back().wk = k;  // ui1 snap 2: a card
        col = (col + 1) % SU_GRID_COLS;
    }
    g_su_col0 = col;  // (the catalog's cards go on in the same line)
    su_wd_cards(v, k, rows, xrows, xn, decided ? &w.kinds.at(k) : nullptr);  // ui1 snap 2: picture cards (ui1.inc)
    g_su_col0 = 0;
    if (n == 0 && !q.empty()) {  // shop-ui: the search is not only this kind's - where else on the page it finds something
        int shown = 0;
        for (size_t c = 0; c < kinds.size() && shown < 4; ++c) {
            if (kinds[c] == k)
                continue;
            size_t m = 0;
            for (uint16_t i : wd_kind_list(kinds[c])) {
                const wd::Piece& p = wd::PIECES[i];
                if (wd_fits(p, sex) && wd_usable(p) && wd_label_lower(i).find(q) != std::string::npos)
                    ++m;
            }
            if (!m)
                continue;
            if (!shown++)
                cc_row(v, 4, "None of the " + kn + " fit '" + g_cc.search + "', but these do:");
            cc_row(v, 6, std::string(WD_SHORT[kinds[c]]) + " with '" + g_cc.search + "'", A_WD_JUMP, page * 100 + static_cast<int>(c),
                   std::to_string(m) + (m == 1 ? " piece" : " pieces"));
        }
        if (!shown) {
            cc_row(v, 4, "Nothing on this page fits the search. Clear the search box to see them all.");
            v.rows.back().pic = 40;  // ui1 snap 2: drawn as an empty list
        }
    } else if (n == 0) {
        cc_row(v, 4, "Nothing fits the search. Clear the search box to see them all.");
        v.rows.back().pic = 40;  // ui1 snap 2: drawn as an empty list
    }
}
// a change: the copy follows at once, the played one when the editor closes; saved with the character or the person
void wd_changed(const std::string& note)
{
    ++g_wd_gen;
    if (g_pe.on)
        g_pe.dirty = true;
    else {
        cc_touch();
        g_wd_changed_in_subj = true;  // creator.inc: when the editor closes, the set goes on the played one at once
    }
    g_cc_note = note;
}
// Lucia and Jason: what they wore in a kind before it was first picked ("<who>'s own" puts it back)
void wd_note_was(WearSet& w, int k)
{
    if (g_pe.on || w.was.count(k) || g_wd_seen.empty())
        return;
    w.was[k] = wd_worn_in(g_wd_seen, k);
}
void wd_press(int act, int arg, int chip)
{
    WearSet& w = wd_cur();
    const std::string who = wd_who();
    switch (act) {
    case A_WD_JUMP:  // a search's "Pants with 'cargo'": that kind, the search kept
        g_wd_keep_search = true;
        [[fallthrough]];
    case A_WD_KIND: {
        const int page = arg / 100, c = arg % 100 + std::max(chip, 0);
        const auto kinds = wd_page_kinds(page, wd_ui_sex());
        if (page >= 0 && page < WD_NPAGES && c >= 0 && c < static_cast<int>(kinds.size()))
            g_wd_sel[page] = kinds[c], ++g_cc.top;
        return;
    }
    case A_WD_ALL:
        g_wd_all = chip >= 0 && chip < 2 ? chip == 1 : !g_wd_all;
        g_cc.search.clear();
        ++g_cc.top;
        g_cc_note = g_wd_all ? "The wardrobe lists the pieces of both sexes now." : "The wardrobe lists the pieces made for this body.";
        return;
    case A_WD_PIECE: {
        if (!wd_arg_ok(arg))
            return;
        const Item p = wd_arg_item(arg);  // a catalog piece in its base variant, or a person's own piece (wear.inc) in theirs
        const int k = wd_arg_kind(arg);
        const std::string& plabel = wd_arg_label(arg);
        if (!w.has(k)) {
            wd_note_was(w, k);
            w.kinds[k] = wd_stack(k) ? wd_worn_in(g_wd_seen, k) : std::vector<Item>{};  // several at once: what they wear stays
        }
        if (!g_pe.on)
            gt_note_pick(w, k, g_cc_who);  // what the game shows there now: the pick wins over it
        auto& v = w.kinds[k];
        const auto it = std::find_if(v.begin(), v.end(), [&](const Item& x) { return x.h == p.h; });
        if (wd_stack(k)) {
            if (it != v.end()) {
                v.erase(it);
                // shop-ui: back to just what was worn before the first pick (a tattoo put on and taken off again): the kind
                // is their own again, not "None" (12-10: the list said None was on though nobody chose it)
                if (const auto wa = w.was.find(k); wa != w.was.end() && wa->second.size() == v.size() &&
                    std::all_of(v.begin(), v.end(), [&](const Item& x) { return wd_item_in(wa->second, x.h); })) {
                    w.kinds.erase(k);
                    wd_changed(plabel + ": off - " + who + "'s own again");
                    return;
                }
                wd_changed(plabel + ": off");
                return;
            }
            const auto pl = wd_places(p.h);  // the piece in its place comes off
            if (!pl.empty())
                v.erase(std::remove_if(v.begin(), v.end(), [&](const Item& x) { return wd_share_place(wd_places(x.h), pl); }), v.end());
            v.push_back(p);
        } else {
            if (v.size() == 1 && v[0].h == p.h)
                return;
            v.assign(1, p);
        }
        wd_changed(plabel + ": on " + who);
        return;
    }
    case A_WD_NONE:
        if (arg < 0 || arg >= WD_N)
            return;
        wd_note_was(w, arg);
        if (!g_pe.on)
            gt_note_pick(w, arg, g_cc_who);
        w.kinds[arg].clear();
        wd_changed(std::string(WD_SHORT[arg]) + ": none");
        return;
    case A_WD_DEFAULT:  // ui2: the category's Default card (cat_reset.inc)
        cr_default(arg);
        return;
    case A_WD_OWN:
        if (arg < 0 || arg >= WD_N || !w.has(arg))
            return;
        w.kinds.erase(arg);
        wd_changed(std::string(WD_SHORT[arg]) + ": " + who + "'s own again");
        return;
    case A_WD_RESET:
        if (arg < 0 || arg >= WD_NPAGES)
            return;
        for (int k : WD_PAGES[arg].kinds)
            w.kinds.erase(k);
        if (arg == 0 && !g_pe.on)  // the page's "any colour" goes off too (its sliders stay where they are)
            g_cc_hair.t[0].on = g_cc_hair.t[1].on = false;
        wd_changed(std::string(WD_PAGES[arg].tab) + ": " + who + "'s own again");
        return;
    default:
        return;
    }
}

// ---- What a body wears without the question of the wardrobe. Reading a body that wears someone's look leaves some of
// that person's pieces out (12-08: the head among them): for Lucia and Jason with a look on, it is what their look
// keeps them in (their look machine's own list), else what they are read to wear.
void wd_cross_was_fix(uint32_t who);
std::vector<Item> wd_main_base(uint32_t who, const std::vector<Item>& cur)
{
    if (who == PERSCHAR_JASON && ol_on() && g_ol.who == who && !g_ol.items.empty()) {
        wd_cross_was_fix(who);  // (a look of the other sex: nothing of another body's clothes is "given back" onto this one)
        return ol_want(cur, g_ol.items);
    }
    if ((who == PERSCHAR_LUCIA || !who) && g_cfg.enabled && g_stage == Stage::Ready && !g_src_items.empty() && contains(cur, g_src_head))
        return want_from(cur);  // the look is on her (the person's head is): what her look machine keeps her in
    return cur;
}
bool wd_bare_for(uint32_t who) { return who == g_who_played && un_manual_on(); }
// A woman's look is on Jason, with a record of her clothes: what he wears is her pieces and clothes with the wardrobe
// set laid over them (ol_want), on whatever body he shows.
bool wd_cross_look(uint32_t who)
{
    return who == PERSCHAR_JASON && ol_on() && g_ol.who == who && !g_ol.items.empty() && ol_cross() && !person_cloth(g_ol.model).empty();
}
// The set for a look of the other sex also keeps what was worn in a kind before it was first picked ("Jason's own" puts
// that back) - read off the body at that pick. For clothes this holds only while they are the clothes of the person
// whose look is on: with a look from before 12-10 they were his own (a man's, worn under her head), and after another
// woman's look they are the last one's. Given back, such a piece went onto this body and stayed - his look machine
// takes a piece of the set's for the wardrobe's business. An entry with a piece of clothing that is not among the
// clothes of the look's person is dropped: that kind is the look's own again (ol_want brings her clothes).
void wd_cross_was_fix(uint32_t who)
{
    if (!g_wear_cross || g_cc_who != who || g_wear.was.empty() || !wd_cross_look(who))
        return;
    const auto& theirs = person_cloth(g_ol.model);
    bool done = false;
    for (auto it = g_wear.was.begin(); it != g_wear.was.end();) {
        uint32_t bad = 0;
        for (const auto& x : it->second)
            if (!bad && ol_clothing(x.h) && !contains(theirs, x.h))
                bad = x.h;
        if (!bad) {
            ++it;
            continue;
        }
        logf("wardrobe: what was worn in %s before it was picked (%08x) is not among the clothes of %s, whose look is on - not kept for giving back",
             it->first >= 0 && it->first < WD_N ? WD_SHORT[it->first] : "a kind", bad, g_ol.label.c_str());
        it = g_wear.was.erase(it), done = true;
    }
    if (done) {
        ++g_wd_gen;
        cc_touch();
    }
}
// With a look of the other sex the list a body wears is its person's pieces and clothes with the wardrobe set laid
// over them - nothing of what the body wore before is carried along. A piece of clothing on the body that this
// list does not have is what a kind just given back, or a try-on that ended, left on it: it comes off with the put-on
// that follows the change. (12-10: only his look machine took it off, by putting the whole look on again - "1 pieces
// of his own clothes are on him", three times between loads at most, with its own line of news in the editor.)
// Never a piece in a kind the set picks or takes off, nor one of the set's own (what the game shows for a picked piece
// is not always that piece; `w` is the whole set, also the kinds that give way to a choice of the game's just now), and
// none of `kept`: those stayed on through a put-on - the game's own, not asked again.
// cross: the list is such a one (the caller's word: wd_cross_look, or Lucia's stand-in on the body of her look's own
// person, whose list is that person's record).
std::vector<uint32_t> wd_cross_left(bool cross, const std::vector<Item>& cur, const std::vector<Item>& want, const WearSet& w, const std::vector<uint32_t>& kept)
{
    std::vector<uint32_t> out;
    if (!cross)
        return out;
    for (const auto& i : cur) {
        if (!ol_clothing(i.h) || contains(want, i.h) || std::find(kept.begin(), kept.end(), i.h) != kept.end() ||
            std::find(out.begin(), out.end(), i.h) != out.end())
            continue;
        bool set = false;
        for (const auto& [k, v] : w.kinds)
            set = set || wd_in_kind(k, i.h) || wd_item_in(v, i.h);
        for (const auto& [k, v] : w.was)
            set = set || wd_item_in(v, i.h);
        if (!set)
            out.push_back(i.h);
    }
    return out;
}
// the sex of the people list's person of model m: 1 a woman, 2 a man, 0 not known
int wd_sex_of_model(uint64_t m)
{
    if (!m)
        return 0;
    const auto& hs = cc_people_hashes();
    for (size_t i = 0; i < hs.size() && i < g_people.size(); ++i)
        if (hs[i] == m)
            return cc_sex(g_people[i].first, cc_tag(g_people[i].first));
    return 0;
}
// The body main character `who` shows now: 1 a woman's, 2 a man's - their own, or that of the person whose look is on
// them (Jason: from the moment the look is put together).
int wd_main_sex(uint32_t who)
{
    if (who == PERSCHAR_JASON) {
        if (g_ol.who == who && g_ol.model && (g_ol.st == OlState::Hold || g_ol.st == OlState::Apply || g_ol.st == OlState::On))
            if (const int s = wd_sex_of_model(g_ol.model))
                return s;
        return 2;
    }
    if (who == PERSCHAR_LUCIA || !who) {
        if (g_cfg.enabled)
            if (const int s = wd_sex_of_model(g_cfg.src_model ? g_cfg.src_model : DEFAULT_SOURCE_MODEL))
                return s;
        return 1;
    }
    return 0;
}
// g_wear is the set for the body the edited character shows now: with a look of the other sex on, that body's own set
// (wear.inc: g_wear_alt, g_wear_cross). Looked at every tick, and whenever a look machine puts its list together.
void wd_sex_sync()
{
    if (!g_cc.loaded)
        return;
    const uint32_t who = g_cc_who ? g_cc_who : PERSCHAR_LUCIA;
    if (who != PERSCHAR_JASON && who != PERSCHAR_LUCIA)
        return;
    // Jason while a look is fetched: he still shows what he showed - decided when the look is put together
    if (who == PERSCHAR_JASON && g_ol.who == who && ol_busy() && g_ol.st != OlState::Hold && g_ol.st != OlState::Apply && g_ol.st != OlState::Back)
        return;
    const int sex = wd_main_sex(who);
    const bool cross = who == PERSCHAR_JASON ? sex == 1 : sex == 2;
    if (cross == g_wear_cross)
        return;
    if (!g_pe.on)  // (a person's try-on is on their own set, not on this one)
        su_prev_back("the body changed");  // shop-ui: given back to the set it was made on, before the other set comes in
    std::swap(g_wear, g_wear_alt);
    g_wear_cross = cross;
    ++g_wd_gen;
    logf("wardrobe: %s shows a %s body now - the wardrobe set for that body is in place (%zu kinds picked; the set for %s body waits, %zu kinds)",
         who == PERSCHAR_JASON ? "Jason" : "Lucia", sex == 1 ? "woman's" : "man's", g_wear.kinds.size(), cross ? "their own" : "the other", g_wear_alt.kinds.size());
}
// Jason with someone's look on: that person's model with their outfit stays in memory while his set is laid over the
// look - the game refuses their pieces without it (12-09: 5 of Abe Gonzales' pieces refused once his hidden copy was
// gone). 0: wait for it.
int wd_hold_look(uint32_t who)
{
    if (who != PERSCHAR_JASON || !ol_on() || g_ol.who != who || !g_ol.model)
        return 2;
    return hold_outfit(g_ol.model);
}
bool tw_wait(vise::NativeHandle h);  // twin.inc (SMOOTH-c): the editor's twin copy is still being dressed like the copy
// one outfit asked of the game for a body: the pieces, and when they are in
struct WdPut {
    int st = 0;  // 1 asked of the game
    uint32_t coll = 0xFFFFFFFF;
    std::pair<uint64_t, uint64_t> req{};
    double at = 0;
    void drop()
    {
        if (coll_valid(coll))
            coll_release(coll);
        coll = 0xFFFFFFFF, st = 0;
    }
    // the pieces asked of the game; false: refused (nothing is put on: never half of it)
    bool ask(const std::vector<Item>& want, std::string* refused)
    {
        drop();
        const uint32_t c = coll_new();
        if (!coll_valid(c))
            return false;
        int bad = 0;
        std::string ref;
        std::vector<uint32_t> bad_h;
        insert_items(c, want, &bad, &ref, &bad_h);
        for (uint32_t h : bad_h)
            wd_extra_refused(h);  // a person's own piece of a set: left out of the sets for a while, the rest goes on
        if (bad > 0 || !internal_request(c)) {
            coll_release(c);
            if (refused)
                *refused = std::to_string(bad) + " of " + std::to_string(want.size()) + " refused: " + ref;
            return false;
        }
        coll = c, req = coll_request_id(c), at = g_now, st = 1;
        return true;
    }
    // 1 on, -1 failed or timed out, 0 still waiting
    int poll(vise::NativeHandle h)
    {
        if (st != 1)
            return -1;
        if (tw_wait(h))  // (edit_twin=1: 1 s at most, so this change is covered too)
            return 0;
        if (request_loaded(req)) {
            const bool ok = apply_request(h, req);
            drop();
            return ok ? 1 : -1;
        }
        if (g_now - at > 10.0) {
            drop();
            return -1;
        }
        return 0;
    }
};

// A piece of the set that is not on the body right after the game put the set on does not show on that body (or is
// not read back from it). It no longer counts as missing: every new try re-dressed the whole body (12-09: "twitching
// of body and clothes on and off"; the editor's copy was dressed three times on every change, and the played one again
// and again every minute). The set itself stays as picked and is put on whole: a piece that shows but is not read back
// stays on.
struct WdSkip {
    std::vector<uint32_t> skip;
    void clear() { skip.clear(); }
    bool has(uint32_t h) const { return std::find(skip.begin(), skip.end(), h) != skip.end(); }
    // after a put-on that went through: the set's pieces of `asked` not on `cur` (the newly left out)
    std::vector<uint32_t> note(const std::vector<Item>& asked, const std::vector<Item>& cur, const WearSet& w)
    {
        std::vector<uint32_t> out;
        for (const auto& x : asked) {
            if (contains(cur, x.h) || has(x.h) || std::find(out.begin(), out.end(), x.h) != out.end())
                continue;
            bool mine = false;  // a piece of the set (never the look's or the body's own: those are always wanted)
            for (const auto& [k, v] : w.kinds)
                mine = mine || wd_item_in(v, x.h);
            for (const auto& [k, v] : w.was)
                mine = mine || wd_item_in(v, x.h);
            if (mine)
                skip.push_back(x.h), out.push_back(x.h);
        }
        return out;
    }
};
// the set without the pieces left out: a kind whose only pieces they were is as if not picked
WearSet wd_without(const WearSet& w, const WdSkip& s)
{
    if (s.skip.empty())
        return w;
    WearSet o = w;
    auto drop = [&](std::vector<Item>& v) {
        const bool had = !v.empty();
        v.erase(std::remove_if(v.begin(), v.end(), [&](const Item& x) { return s.has(x.h); }), v.end());
        return had && v.empty();
    };
    for (auto it = o.kinds.begin(); it != o.kinds.end();)
        if (drop(it->second))
            o.was.erase(it->first), it = o.kinds.erase(it);
        else
            ++it;
    for (auto it = o.was.begin(); it != o.was.end();)
        if (drop(it->second))
            it = o.was.erase(it);
        else
            ++it;
    return o;
}
// 12-10 (owner: "when i click none for beard it keeps switching between two outfits" - "it switches between removing my
// outer layer and putting it back on"): two picked pieces the game cannot show together (his T-shirt and a long-sleeve top
// filed under bras) - after each put-on one of them was left out, but every change of the set (a beard, Surprise me) cleared
// that and asked for both again, and the game showed the other one each time. A left-out piece stays left out through a
// change that does not touch its own area: clothing pieces while the clothing picks are the same, a hair or body piece
// while its own kind is the same.
void wd_skip_keep(WdSkip& s, const WearSet& was_set, const WearSet& now_set)
{
    if (s.skip.empty())
        return;
    const auto same_kind = [&](int k) {
        const auto a = was_set.kinds.find(k), b = now_set.kinds.find(k);
        const bool ka = a != was_set.kinds.end(), kb = b != now_set.kinds.end();
        if (ka != kb || (ka && !(a->second == b->second)))
            return false;
        const auto c = was_set.was.find(k), d = now_set.was.find(k);
        const bool wa = c != was_set.was.end(), wb = d != now_set.was.end();
        return wa == wb && (!wa || c->second == d->second);
    };
    bool cloth_same = true;
    for (int k = 0; k < static_cast<int>(std::size(wd::CATS)) && cloth_same; ++k)
        if (wd::CATS[k].group == 0)
            cloth_same = same_kind(k);
    s.skip.erase(std::remove_if(s.skip.begin(), s.skip.end(),
                                [&](uint32_t h) {
                                    const wd::Piece* p = wd_find(h);
                                    if (!p || p->cat >= std::size(wd::CATS))
                                        return true;
                                    return wd::CATS[p->cat].group == 0 ? !cloth_same : !same_kind(p->cat);
                                }),
                 s.skip.end());
}
// The body area a clothing kind covers (bits: 1 upper body, 2 legs, 4 feet, 8 head); 0 for the rest.
int wd_area(int k)
{
    if ((k >= 0 && k <= 7) || k == 28)
        return 1;
    if (k == 8 || k == 9)
        return 1 | 2;
    if (k >= 10 && k <= 14)
        return 2;
    if (k == 15 || k == 16)
        return 4;
    if (k >= 17 && k <= 19)
        return 8;
    return 0;
}
// Pieces the game swaps with each other: left out pieces of the set not on the body now while another left-out piece of
// the same area is on it (each has been the one left out in turn, with the same clothing picks). Asked for together, the
// game shows one or the other at every put-on; the one on now stays and the other is no longer asked for (a piece that
// shows but is never read back never has such a partner, so it is still asked for).
WdSkip wd_swapped(const WdSkip& s, const std::vector<Item>& cur)
{
    WdSkip out;
    for (uint32_t x : s.skip) {
        const wd::Piece* px = wd_find(x);
        if (!px || contains(cur, x) || wd_area(px->cat) == 0)
            continue;
        for (uint32_t y : s.skip) {
            const wd::Piece* py = wd_find(y);
            if (y != x && py && contains(cur, y) && (wd_area(py->cat) & wd_area(px->cat))) {
                out.skip.push_back(x);
                break;
            }
        }
    }
    return out;
}
// the set with the swapped pieces taken out of their kinds; the kind stays picked (empty: taken off), so the look's own
// piece of that kind does not come back in their place and swap with the one on
WearSet wd_without_swapped(const WearSet& w, const WdSkip& s)
{
    if (s.skip.empty())
        return w;
    WearSet o = w;
    for (auto& [k, v] : o.kinds)
        v.erase(std::remove_if(v.begin(), v.end(), [&](const Item& x) { return s.has(x.h); }), v.end());
    return o;
}
bool wd_satisfied_but(const std::vector<Item>& cur, const WearSet& w, bool bare, const WdSkip& s) { return wd_satisfied(cur, wd_without(w, s), bare); }
std::string wd_names(const std::vector<uint32_t>& hs)
{
    std::string out;
    for (uint32_t h : hs) {
        if (!out.empty())
            out += ", ";
        if (const wd::Piece* p = wd_find(h))
            out += wd_label(*p);
        else if (const WdExtra* x = wd_extra(h))
            out += x->label;
        else {
            char b[16];
            snprintf(b, sizeof b, "%08x", h);
            out += b;
        }
    }
    return out;
}

// ---- The editor's copy: what is picked goes on at once (in the copy's own script)
WdPut g_wd_copy;
uint32_t g_wd_copy_gen = 0;
double g_wd_copy_next = 0;
std::vector<Item> g_wd_copy_last;  // a person's copy: what was last put on it
int g_wd_copy_tries = 0;           // the same pieces put on again because the copy does not show them all
WdSkip g_wd_copy_skip;             // pieces of the set the copy does not show: no longer missing, until the next change
bool g_wd_copy_check = false;      // the last put-on went through: what is missing next does not show
uint32_t g_wd_copy_skip_gen = 0, g_wd_copy_skip_who = 0;  // the set and the character the left-out pieces were noted for
WearSet g_wd_copy_skip_set;  // the set at that time (wd_skip_keep: a change elsewhere keeps them left out)
bool g_wd_copy_left_due = false;       // the set changed: clothing it left on the copy comes off with the next put-on (wd_cross_left)
std::vector<uint32_t> g_wd_copy_kept;  // such pieces that stayed on through a put-on: the game's own on this copy
bool su_tryon_on();  // creator.inc: a piece is only tried on now
// rv7e (12-11): the card pictures' bake (thumbs.inc, build B) puts pieces on the copy through the set itself; while it has
// changed the set this points at the set from before the bake (else null). Such a piece is only put on for its picture -
// never a list the copy settled in, never what goes on the played one at the close.
const WearSet* g_wd_bake_saved = nullptr;
// note 7i (12-11): the list the copy last settled in - read when its last put-on had gone through and been looked at again,
// with no try-on on - and the set it was read under (wd_close_list)
struct WdSettled {
    uint32_t who = 0;
    std::vector<Item> items;
    WearSet set;
    double at = 0;
} g_wd_copy_settled;
bool wd_copy_asking() { return g_wd_copy.st == 1; }
void wd_copy_reset()
{
    g_wd_copy.drop();
    g_wd_copy_gen = 0, g_wd_copy_next = 0, g_wd_copy_tries = 0;
    g_wd_copy_last.clear();
    g_wd_copy_check = false;  // (the pieces a copy does not show stay known for the next copy of the same one: wd_copy_tick)
    g_wd_copy_settled = WdSettled{};
    g_wd_seen.clear();
}
void wd_copy_tick(CcDoll& d)
{
    if (d.st != CcDoll::On || !d.ptr || d.mir != 0 || !exists(d.h))
        return;
    // Lucia's stand-in on the body of her look's own person (creator.inc, g_subj.cross: a man's look is on her). Her look
    // works through her own model and rests on such a copy (plugin.cpp); the wardrobe dresses it as the body swap dresses
    // that body in the world - his record as read when the copy was asked for, with her set for that body laid over it.
    const bool rec = !g_pe.on && d.look && d.who == PERSCHAR_LUCIA && g_subj.on && g_subj.cross && !d.look_items.empty();
    if (g_wd_copy.st == 1) {
        const int r = g_wd_copy.poll(d.h);
        if (r != 0) {
            g_wd_copy_next = g_now + (r > 0 ? 0.6 : 2.0);
            g_wd_copy_check = r > 0;
            if (r > 0 && rec && !d.dressed_at)
                d.dressed_at = g_now;  // (creator.inc: the copy is shown from now)
            if (r < 0) {
                logf("wardrobe: the copy's pieces did not go on");
                if (rec)
                    d.look_put = false;  // his record is not on it yet: asked again (three tries, as for any set)
            }
        }
        return;
    }
    if (g_pe.on && g_pe.look_apply != 0)
        return;  // the person's look is still going on
    if (!g_pe.on && ol_busy())
        return;  // his look machine is at work on the copy
    if (g_now < g_wd_copy_next && g_wd_copy_gen == g_wd_gen)
        return;
    static double look_wait = 0;  // (below) looked at again a moment later, not on every tick
    if (g_now < look_wait)
        return;
    g_wd_copy_next = g_now + 1.0;
    const auto cur = capture(d.h);
    if (cur.empty()) {
        if (rec && !d.look_put)
            g_wd_copy_next = g_now + 0.1;  // a fresh copy whose pieces are still coming in: his record is waiting to go on
        return;
    }
    // (12-11, "outfit not matching from the menu to the character") The stand-in has just put the played one's pieces on
    // the copy: read in the same pass, the copy still showed the fresh copy's own clothes (the game's default T-shirt,
    // shorts and slip-ons), and the put-on built from that list took his clothes off the copy again - at every open. The
    // wardrobe builds on the copy only once it wears what the played one wears (or after 1.5 s).
    if (!g_pe.on && d.mir_ok && !d.mirror.empty() && g_now - g_wd_copy_mirror_at < 1.5) {
        size_t miss = 0;
        for (const auto& m : d.mirror)
            miss += !contains(cur, m.h);
        if (miss > 2) {
            g_wd_copy_next = g_now + 0.1;
            return;
        }
    }
    // Lucia's fresh copy wears her own look for a moment: her look machine dresses it, with the set laid over the look.
    // Asked for before that, the copy was dressed twice within a second - first in her own look with the set, then in the
    // person's (12-10). Waited for at most 4 s from the copy coming in.
    if (!g_pe.on && !rec && d.who == PERSCHAR_LUCIA && g_cfg.enabled && g_stage == Stage::Ready && !g_src_items.empty() && !contains(cur, g_src_head) &&
        g_now - d.at < 4.0) {
        look_wait = g_now + 0.15;
        return;
    }
    const WearSet& w = wd_cur();
    if (!g_pe.on && !w.empty() && wd_hold_look(d.who) == 0)
        return;  // the look's person is still coming into memory
    if (!w.empty() && wd_hold_set(w) == 0)
        return;  // the owner of one of people's own pieces in the set is still coming into memory
    // A person of the world: their own pieces are the game's only while their model with that outfit is asked for. The
    // making of the fresh copy asks for it and lets it go: a moment later the game refused the very pieces the copy wore,
    // and with them the whole put-on (12-10: Alicia from the list - 15 of 45 refused, a try-on showed nothing). Asked for
    // from the first pick on and kept while the person is in the editor (their look's person: pe_look_step holds that one).
    if (g_pe.on && !g_pe.look && (!w.empty() || !g_wd_copy_last.empty()) && hold_outfit(g_pe.model, npc_own_kit()) == 0)
        return;  // their outfit is still coming into memory
    const bool changed = g_wd_copy_gen != g_wd_gen;
    const bool just_put = !changed && g_wd_copy_check;  // the last put-on went through, and this is the first look at the copy since
    g_wd_copy_gen = g_wd_gen;
    if (!changed && !just_put && !g_pe.on && !su_tryon_on() && !g_wd_bake_saved)  // (note 7i: what it settled in, for the close)
        g_wd_copy_settled.who = d.who, g_wd_copy_settled.items = cur, g_wd_copy_settled.set = wd_cur(), g_wd_copy_settled.at = g_now;
    if (changed) {
        g_wd_copy_tries = 0, g_wd_copy_check = false;
        g_wd_copy_left_due = true, g_wd_copy_kept.clear();
        // A new copy of the same character with the same set: the pieces the last copy did not show are not missed on
        // this one either (12-10: every opening of the editor dressed the copy once more for "Blonde Balayage").
        const uint32_t skip_who = g_pe.on ? g_pe.who ^ 0x80000000u : d.who;
        if (g_wd_copy_skip_who != skip_who)
            g_wd_copy_skip.clear();
        else if (g_wd_copy_skip_gen != g_wd_gen) {
            const size_t before = g_wd_copy_skip.skip.size();
            wd_skip_keep(g_wd_copy_skip, g_wd_copy_skip_set, wd_cur());
            static size_t said = 0;
            if (g_wd_copy_skip.skip.size() != said && !g_wd_copy_skip.skip.empty())
                logf("wardrobe: the set changed elsewhere - %zu of %zu pieces the copy of %s does not show stay left out", g_wd_copy_skip.skip.size(), before,
                     wd_who().c_str());
            said = g_wd_copy_skip.skip.size();
        }
        g_wd_copy_skip_gen = g_wd_gen, g_wd_copy_skip_who = skip_who;
        g_wd_copy_skip_set = wd_cur();
    }
    else if (g_wd_copy_check) {  // just put on: a piece of the set not on the copy now does not show on it
        g_wd_copy_check = false;
        const auto left = g_wd_copy_skip.note(g_wd_copy_last, cur, w);
        if (!left.empty())
            logf("wardrobe: the copy of %s does not show %s - not put on again for it until the next change", wd_who().c_str(), wd_names(left).c_str());
        if (!g_pe.on && d.mir_ok && !d.mirror.empty()) {  // (note 7i) a piece of the played one's that did not go on the copy: said, still listed as worn
            std::vector<uint32_t> gone;
            for (const auto& m : d.mirror)
                if (contains(g_wd_copy_last, m.h) && !contains(cur, m.h))
                    gone.push_back(m.h);
            static std::vector<uint32_t> said;
            if (!gone.empty() && gone != said)
                logf("wardrobe: the copy of %s does not show %zu of the played one's own pieces (%s) - the game did not take them on the copy; still listed as worn",
                     wd_who().c_str(), gone.size(), wd_names(gone).c_str());
            said = gone;
        }
    }
    std::vector<Item> want;
    if (g_pe.on) {
        g_wd_seen = cur;
        const WdSkip sw = wd_swapped(g_wd_copy_skip, cur);
        want = wd_merge(g_pe.look ? g_pe.look_items : npc_own(), wd_without_swapped(w, sw), false);
        bool missing = false;  // the game dropped a piece of the set
        for (const auto& [k, v] : w.kinds)
            for (const auto& x : v)
                missing = missing || (!contains(cur, x.h) && !g_wd_copy_skip.has(x.h));
        if (wd_same(want, g_wd_copy_last) && !missing)
            return;
        if (w.empty() && g_wd_copy_last.empty())
            return;  // nothing picked, nothing put on
    } else {
        // Note 7i (12-11): the played Lucia's own copy wears all of her pieces (the stand-in put the played one's list on
        // it). Her look's base read off the copy left 7 of her 43 pieces out (her brow and hair colours among them): the
        // menu showed her without them. A piece of the played one's that the copy still wears stays in its base (not one
        // something else took off since: Back to the original puts the default outfit on, and that one stays).
        const bool own = !rec && d.who == PERSCHAR_LUCIA && d.mir_ok && !d.mirror.empty() && !g_subj.cross && g_subj.real_who == d.who;
        auto base = rec ? d.look_items : wd_main_base(d.who, cur);
        if (own)
            for (const auto& i : cur)
                if (!contains(base, i.h) && contains(d.mirror, i.h))
                    base.push_back(i);
        const bool bare = wd_bare_for(d.who);
        const WearSet we = gt_main_set(d.who);  // as it goes on in the world: a kind the game made a new choice in gives way
        const WdSkip sw = wd_swapped(g_wd_copy_skip, cur);
        want = wd_merge(base, wd_without_swapped(we, sw), bare);
        static std::vector<uint32_t> sw_said;
        if (!sw.skip.empty() && sw.skip != sw_said)
            logf("wardrobe: the game shows only one of two picked pieces on the copy of %s and swapped them at every put-on - %s (not on now) "
                 "no longer asked for until the clothing changes", wd_who().c_str(), wd_names(sw.skip).c_str());
        sw_said = sw.skip;
        g_wd_seen = rec ? want : base;  // (his look machine's and her look's lists come with the set laid over them already)
        // a look of the other sex: what the change of the set left on the copy comes off (wd_cross_left)
        auto left = g_wd_copy_left_due ? wd_cross_left(!bare && (rec || wd_cross_look(d.who)), cur, want, w, g_wd_copy_kept) : std::vector<uint32_t>{};
        if (!left.empty() && just_put) {  // still on after a put-on without them: the game keeps them on this copy
            g_wd_copy_kept.insert(g_wd_copy_kept.end(), left.begin(), left.end());
            logf("wardrobe: the copy of %s keeps %s on though neither the look nor the set has it - left to the game until the next change", wd_who().c_str(),
                 wd_names(left).c_str());
            left.clear();
        }
        if (left.empty()) {
            g_wd_copy_left_due = false;
            if ((!rec || d.look_put) && wd_satisfied_but(cur, we, bare, g_wd_copy_skip))
                return;  // (his record goes on once whatever the set: a fresh copy wears what the game gave it)
        } else if (g_wd_copy_tries == 0 && !(rec && !d.look_put))  // (not what a fresh copy of his wears before his record goes on)
            logf("wardrobe: %s left on the copy of %s by the change of the set - taken off with this put-on", wd_names(left).c_str(), wd_who().c_str());
    }
    if (++g_wd_copy_tries > 3) {  // three tries and still not all on: left as it is until the next change
        if (g_wd_copy_tries == 4)
            logf("wardrobe: the copy of %s does not take all of the set after three tries - left as it is until the next change", wd_who().c_str());
        return;
    }
    std::string why;
    if (g_wd_copy.ask(want, &why)) {
        g_wd_copy_last = want;
        if (rec && !d.look_put)
            d.look_put = true, logf("wardrobe: the copy of %s is the body of %s look's own person - their record (%zu pieces) goes on it with the set", wd_who().c_str(),
                                    d.who == PERSCHAR_JASON ? "his" : "her", d.look_items.size());
        if (changed)
            logf("wardrobe: %zu pieces asked for on the copy of %s", want.size(), wd_who().c_str());
    } else {
        g_wd_copy_next = g_now + 2.0;
        logf("wardrobe: the copy's pieces were refused (%s)", why.c_str());
        if (g_wd_copy_tries >= 3)  // the last try: said in the panel too (a try-on read "Trying on" over a body that had not changed)
            g_cc_note = "The game did not take these pieces just now: nothing was put on " + wd_who() + ".";
    }
}

// Note 7i (12-11, the owner's close at 00:49:45 local): the editor closed 0.45 s after a try-on was given back - the copy
// still wore the helmet only tried on, its put-back on the way, and the one write put that helmet on the played Lucia. The
// list at the close is the one the copy settled in: read now when nothing is on its way to it; else the list it last
// settled in under this same set; else the copy's pieces with the set laid over them, as its keeper would put them.
bool wd_same_kinds(const std::map<int, std::vector<Item>>& a, const std::map<int, std::vector<Item>>& b)
{
    if (a.size() != b.size())
        return false;
    for (const auto& [k, v] : a) {
        const auto it = b.find(k);
        if (it == b.end() || !wd_same(v, it->second))
            return false;
    }
    return true;
}
bool wd_set_same(const WearSet& a, const WearSet& b) { return wd_same_kinds(a.kinds, b.kinds) && wd_same_kinds(a.was, b.was); }
std::vector<Item> wd_close_list(const CcDoll& d)
{
    auto cur = capture(d.h);
    const char* why = su_tryon_on()        ? "a piece only tried on"
                      : g_wd_bake_saved     ? "a piece only put on for its picture"
                      : g_wd_copy.st == 1   ? "a put-on on its way"
                      : g_wd_copy_gen != g_wd_gen ? "the set changed a moment ago"
                                            : nullptr;
    const WearSet& set_now = g_wd_bake_saved ? *g_wd_bake_saved : wd_cur();  // (a bake: the set from before it)
    if (!why)
        return cur;
    auto diff = [&](const std::vector<Item>& to) {
        std::string o;
        char b[16];
        for (const auto& i : to)
            if (!contains(cur, i.h))
                snprintf(b, sizeof b, " +%08x", i.h), o += b;
        for (const auto& i : cur)
            if (!contains(to, i.h))
                snprintf(b, sizeof b, " -%08x", i.h), o += b;
        return o.empty() ? std::string(" the same") : o;
    };
    const WdSettled& s = g_wd_copy_settled;
    if (s.who == d.who && !s.items.empty() && wd_set_same(s.set, set_now)) {
        logf("wardrobe: the editor closed while the copy's pieces were changing (%s) - the list it settled in %.1f s ago under the same set "
             "goes on her (%zu pieces; against what it wore this moment:%s)", why, g_now - s.at, s.items.size(), diff(s.items).c_str());
        return s.items;
    }
    const WdSkip sw = wd_swapped(g_wd_copy_skip, cur);
    auto out = wd_merge(cur, wd_without_swapped(g_wd_bake_saved ? *g_wd_bake_saved : gt_main_set(d.who), sw), wd_bare_for(d.who));
    logf("wardrobe: the editor closed while the copy's pieces were changing (%s), no settled list under this set - the copy's pieces with the "
         "set laid over them go on her (%zu pieces:%s)", why, out.size(), diff(out).c_str());
    return out;
}

// ---- Note 7i (12-11): the menu is what the played one gets. At the close of the editor on the played Lucia's own copy
// the list of pieces the copy wears (read off it at the close, creator.inc) is put on her as it is, in one write - not
// the set laid over her own base again (that base kept pieces the copy no longer wore: 12-11 00:26, a jacket and
// runners only on her, and the jersey of the set did not show under them). While the list is fresh the dress gate
// answers the game's re-dress that follows our own put-on with this list, never with an older outfit of ours, and the
// keeper puts nothing else on her. The match line 3 s after the close compares; not equal: the list goes on once more.
struct WdExact {
    uint32_t who = 0;
    std::vector<Item> items;
    double at = 0;
    uint32_t gen = 0;    // the set at the close: a change after it ends the list
    int puts = 0;        // our writes of it
    bool again = false;  // the match line was not equal: once more
};
WdExact g_wd_exact;
bool wd_exact_live(uint32_t who)
{
    WdExact& e = g_wd_exact;
    if (!e.who)
        return false;
    if (e.who != who || e.gen != g_wd_gen || g_cc.open || g_now - e.at > 30.0) {
        logf("wardrobe: the copy's list from the close is done with (%s)", e.who != who ? "another character is played" : e.gen != g_wd_gen ? "the set changed" : g_cc.open ? "the editor opened" : "30 s");
        e = WdExact{};
        return false;
    }
    return true;
}
void wd_exact_note(uint32_t who, std::vector<Item> items)
{
    g_wd_exact = WdExact{};
    const char* name = who == PERSCHAR_JASON ? "Jason" : "Lucia";
    if (items.size() < 8) {
        logf("wardrobe: the copy of %s read only %zu pieces at the close - its list is not put on her (the set goes on as before)", name, items.size());
        return;
    }
    if (who == PERSCHAR_LUCIA && g_cfg.enabled && g_stage == Stage::Ready && g_src_head && !contains(items, g_src_head)) {
        logf("wardrobe: the copy of %s was read without the look's head at the close - its list is not put on her (the set goes on as before)", name);
        return;
    }
    g_wd_exact.who = who, g_wd_exact.items = std::move(items), g_wd_exact.at = g_now, g_wd_exact.gen = g_wd_gen;
    g_wd_keep_kick = g_now;  // the keeper at once
    logf("wardrobe: the editor closed - the %zu pieces the copy of %s wears go on the played one as they are, in one write", g_wd_exact.items.size(), name);
}
// orig.inc's match line at the close was not equal: the list once more (once)
bool wd_exact_again(uint32_t who)
{
    if (!wd_exact_live(who) || g_wd_exact.puts != 1 || g_wd_exact.again)
        return false;
    g_wd_exact.again = true;
    g_wd_exact.at = g_now;  // (its 30 s from here)
    g_wd_keep_kick = g_now;
    return true;
}
// ---- The played Lucia or Jason: their set stays on, in every look and through the story. The game's own changes in a
// shop or at a barber's (a piece of a picked kind that is new, neither the set's nor what was worn before) go into the set.
WdPut g_wd_keep;
bool bs_body_ours_now();  // bodyswap.inc: the played one is on the other body, and this tick runs in the script that made it
// The wardrobe is at work on the body his look machine looks at (the editor's copy, or the played one): a put-on is
// asked for, or the set changed a moment ago and the put-on for it comes next. Until that is through, a piece of
// clothing his look does not have is the wardrobe's to take off (wd_cross_left) - no reason to put the whole look on
// again (12-10, a try-on that ended: the look went on again 7 ms after the wardrobe had asked for the right pieces).
bool wd_at_work()
{
    static uint32_t gen = 0;
    static double at = -1e9;
    if (gen != g_wd_gen)
        gen = g_wd_gen, at = g_now;
    return (g_subj.on ? g_wd_copy.st == 1 : g_wd_keep.st == 1) || g_now - at < 2.5;
}
double g_wd_keep_done_at = -1e9;  // SMOOTH (close hold): when the keeper last looked at the played one and found nothing to put on
void wd_keep_tick()
{
    // bodyswap.inc: the played one is on the body of their look's person. The set for that body (picked with the look
    // on: nails, hair, clothes) goes onto it too (12-10: nails picked for Jason as a woman showed in the editor only) -
    // from the body's own script, the only one that may dress it.
    if (g_bs_on && !bs_body_ours_now())
        return;
    static double next = 0;
    static int fails = 0;  // put on (or asked) without the set showing afterwards
    static std::map<uint32_t, double> fresh_since;  // a new piece of a picked kind: since when it is worn
    static WdSkip skip;                             // pieces of the set this body does not show
    static std::vector<Item> asked;                 // the last put-on
    static bool check = false;                      // it went through: what is missing next does not show
    static uint32_t gen_seen = 0, who_seen = 0, load_seen = 0;
    static uint64_t look_seen = 0;
    static double kick_seen = 0;
    static const char* held_said = nullptr;
    static vise::NativeHandle asked_on{};           // the body the last put-on was asked for
    static bool left_due = false;                   // the set changed: clothing it left on him comes off with the next put-on (wd_cross_left)
    static std::vector<uint32_t> kept;              // such pieces that stayed on through a put-on: the game's own on this body
    // nopoll N5 (12-11): what the body wore at the first look after each put-on that went through (the game's answer to
    // it). The set is put on again only when the body wears something else than an answer (the game dressed it anew)
    // or the set, the look, the character or a load changed - never again for the same answer, and no try a minute
    // (12-11: "wears the set again" every 1-3 s on a body whose answer never changed).
    static std::vector<std::vector<Item>> answers;
    static bool answer_said = false;
    static std::vector<Item> tried_on;  // what the body wore when the set was last asked for (review 12-11 #5)
    if (g_cc.open)
        return;
    {  // the set, the played one or the look changed, or the editor closed with a changed set: afresh and at once
        // (12-09: after three tries that did not show in full the keeper waited a minute - also for a new set)
        // (the look put on again is the same look: what does not show stays known)
        const uint64_t look = g_who_played == PERSCHAR_JASON && g_ol.st != OlState::Off && g_ol.who == g_who_played ? g_ol.model
                              : g_who_played == PERSCHAR_LUCIA && g_cfg.enabled                                     ? g_cfg.src_model + 1
                                                                                                                    : 0;
        if (gen_seen != g_wd_gen || who_seen != g_who_played || look_seen != look || kick_seen != g_wd_keep_kick) {
            if (kick_seen != g_wd_keep_kick)
                next = 0, held_said = nullptr;
            gen_seen = g_wd_gen, who_seen = g_who_played, look_seen = look, kick_seen = g_wd_keep_kick;
            fails = 0, check = false, skip.clear();
            left_due = true, kept.clear();
            answers.clear(), answer_said = false, tried_on.clear();
        }
        if (load_seen != g_load_over_gen)  // a loading or black screen is over (sleep, a cut, a save): looked at afresh
            load_seen = g_load_over_gen, fails = 0, check = false, skip.clear(), fresh_since.clear(), kept.clear(),  // (a piece from before it is no choice)
                answers.clear(), answer_said = false, tried_on.clear();
    }
    const bool rush = g_wd_keep_kick > 0 && g_now - g_wd_keep_kick < 20.0;  // the editor just closed with a changed set
    if (g_now < next)
        return;
    next = g_now + (rush ? 0.25 : 1.0);
    auto held = [&](const char* why) {  // why the new set is not on him yet: written once per reason
        if (rush && held_said != why)
            held_said = why, logf("wardrobe: %s's new set waits - %s", wd_who().c_str(), why);
    };
    if (!g_who_played || g_cc_who != g_who_played || g_subj.on) {
        if (!g_subj.on)
            g_wd_keep_done_at = g_now;
        held("the set is not the played character's");
        return;
    }
    // The body that is dressed must be the character the set is for (who_fresh, plugin.cpp). 12-09 23:23, the log: the
    // editor closed on Jason's copy with Lucia played, and in that pass she was still taken for him - his look with his
    // set laid over it, his body hair with them, was asked for and put on her a second later.
    if (!who_fresh()) {
        static double said = -1e9;
        if (g_now - said > 10.0)
            said = g_now, logf("wardrobe: the game plays another character than the set is for - nothing is put on until that is read (%s)",
                               g_wd_keep.st == 1 ? "a put-on asked for the one before is dropped" : "nothing was asked");
        if (g_wd_keep.st == 1)
            g_wd_keep.drop();  // asked for the one played before: never put on this one
        return;
    }
    if (g_who_played == PERSCHAR_JASON && g_ol.who != g_who_played)
        return;  // his look is not read yet: which body he shows (and so which set is his now) is not known
    if (g_wear.empty() && !g_wd_exact.who) {
        g_wd_keep_done_at = g_now;
        held("the set is not the played character's");
        return;
    }
    const auto me = player_ped();
    if (!me.valid())
        return;
    if (g_wd_keep.st == 1) {
        if (g_ol_put_at >= g_wd_keep.at) {  // his look machine dressed him after this was asked: it was built from the body before
            g_wd_keep.drop();
            next = g_now + 0.5;
            logf("wardrobe: %s's set was asked for before his look machine dressed him - dropped, built again from the body after it", wd_who().c_str());
            return;
        }
        if (me.lo != asked_on.lo || me.hi != asked_on.hi) {  // another body is played by now: what was asked is not its
            g_wd_keep.drop();
            logf("wardrobe: the set was asked for another body than the one played now - dropped, not put on");
            return;
        }
        const int r = g_wd_keep.poll(me);
        if (r != 0) {
            check = r > 0;
            logf("wardrobe: %s wears the set again=%d%s", wd_who().c_str(), r > 0, rush ? " (the set from the editor)" : "");
        }
        return;
    }
    {
        vise::NativeCall nc{};
        if (call(0x5729033625EDA6F2ULL, nc) && nc.return_bool()) {  // _IS_CUTSCENE_PLAYING: the game dresses for its cut
            held("a cutscene plays");
            return;
        }
    }
    if (ol_busy() || (g_cfg.enabled && (g_who_played == PERSCHAR_LUCIA) && g_stage != Stage::Ready)) {
        held("the look is going on (the set goes with it)");
        return;
    }
    // (12-11 01:35, the "monster" Jason) His own look going back on him at the editor's close: the set goes on after it,
    // built from the body it left - never from the body before it (that one still wore the person's head and body).
    if (g_who_played == PERSCHAR_JASON && (g_ol_back_real || g_ol_backing_real)) {
        held("his own look is going back on him (the set goes on after it)");
        return;
    }
    if (g_now - g_ol_put_at < 0.5) {
        held("his look machine has just dressed him (the set is built from the body after it)");
        return;
    }
    // No "the game has the player" gate (12-09): the native thought to say so (0xBF3072E0CFFAE89E) says 0 all the time
    // in this game, so the keeper never put a set on - a new set reached him only when something else re-dressed him
    // (~30 s). In a shop or at a barber's the game's new piece of a picked kind is left alone for its 4 s (below) and
    // then kept; kinds not picked are the game's anyway.
    if (wd_hold_look(g_who_played) == 0) {
        held("the look's person is still coming into memory");
        return;
    }
    if (wd_hold_set(g_wear) == 0) {
        held("the owner of a person's piece in the set is still coming into memory");
        return;
    }
    const auto cur = capture(me);
    if (cur.empty())
        return;
    if (wd_exact_live(g_who_played)) {  // note 7i: the copy's list from the close, as it is
        WdExact& e = g_wd_exact;
        const bool due = e.puts == 0 || (e.again && e.puts == 1);
        if (!due) {
            g_wd_keep_done_at = g_now;
            return;  // on her (or asked for): nothing else goes on her while it is fresh
        }
        if (wd_same(cur, e.items) && !e.again) {
            e.puts = 1;
            g_wd_keep_done_at = g_now;
            logf("wardrobe: %s already wears the %zu pieces of the copy - nothing put on", wd_who().c_str(), e.items.size());
            return;
        }
        std::string why;
        if (!g_wd_keep.ask(e.items, &why)) {
            logf("wardrobe: the copy's list (%zu pieces) was refused by the game (%s) - the set goes on as before", e.items.size(), why.c_str());
            e = WdExact{};
            return;
        }
        ++e.puts;
        asked = e.items, asked_on = me;
        fails = 0;
        // the set's pieces the copy did not show are not missed on her either (else the keeper would lay the set over
        // her base again once the list is done with, and the menu would not be what she wears)
        for (const auto& [k, v] : g_wear.kinds)
            for (const auto& x : v)
                if (!contains(e.items, x.h) && !skip.has(x.h))
                    skip.skip.push_back(x.h);
        logf("wardrobe: the copy's %zu pieces asked for on %s in one write%s:%s", e.items.size(), wd_who().c_str(), e.puts > 1 ? " (once more)" : "",
             gt_diff(cur, e.items).c_str());
        return;
    }
    if (g_wear.empty()) {
        g_wd_keep_done_at = g_now;
        return;  // (an empty set with the copy's list done with: nothing of the wardrobe's to put on)
    }
    const bool bare = un_manual_on();
    // With the dress gate (dressgate.inc) the game's own outfits already come with the set, and a kind in which the
    // game shows a new choice of its own (a shop's, the wardrobe's, a cutscene's) gives way to it: the set as it goes on
    // now is that one, and nothing is taken into the set by waiting (the 4 s rule below took a shop's previews in).
    wd_cross_was_fix(g_who_played);  // before the set is taken as it goes on now: nothing of another body's clothes is "given back"
    const bool gate = gt_active(g_who_played);
    const WearSet eff = gate ? gt_main_set(g_who_played) : g_wear;
    if (g_who_played == PERSCHAR_JASON && ol_on() && g_ol.who == g_who_played) {
        // his own pieces back on him (bed, a shop, the game's wardrobe): the look itself is gone - his look machine puts
        // it back with the set laid over it (both at once re-dressed him twice)
        const auto want = wd_merge(wd_main_base(g_who_played, cur), eff, bare);
        for (const auto& i : g_ol.own)
            if (!ol_clothing(i.h) && contains(cur, i.h) && !contains(g_ol.items, i.h) && !contains(want, i.h) &&
                std::find(g_ol.stays.begin(), g_ol.stays.end(), i.h) == g_ol.stays.end() &&
                std::find(g_ol.kept.begin(), g_ol.kept.end(), i.h) == g_ol.kept.end()) {  // (kept: the game puts it on him whatever he wears - his look machine no longer acts on it)
                held("his own look is back on him - his look machine puts the look on again, with the set");
                return;
            }
    }
    if (g_who_played == PERSCHAR_LUCIA && g_cfg.enabled && g_stage == Stage::Ready && !g_src_items.empty() && g_src_head && !contains(cur, g_src_head)) {
        held("her own look is back on her - her look puts the person's look on again, with the set");
        return;  // the same for Lucia: her look's own checks put it right
    }
    const bool just_put = check;  // the last put-on went through, and this is the first look at him since
    if (check) {  // just put on: a piece of the set not on him now does not show on this body
        check = false;
        if (answers.size() >= 4)
            answers.erase(answers.begin());
        answers.push_back(cur);
        answer_said = false;
        const auto left = skip.note(asked, cur, g_wear);
        if (!left.empty())
            logf("wardrobe: %s's body does not show %s - the set is not put on again for it", wd_who().c_str(), wd_names(left).c_str());
    }
    // a shop or a barber's: a catalog piece of a picked kind that is new (not the set's, not worn before it was
    // picked) and stays on for 4 s with the player in control is the player's choice: it goes into the set
    bool took = false, waiting = false;
    for (const auto& i : cur) {
        if (gate || g_wear_cross)
            break;  // the game's own choices are known from its outfits: they give way by themselves
                    // (and with a look of the other sex on, the game's shops sell for the character's own body: nothing is taken in)
        const wd::Piece* p = wd_find(i.h);
        if (!p || !g_wear.has(p->cat) || wd_item_in(g_wear.kinds.at(p->cat), i.h) || (g_wear.was.count(p->cat) && wd_item_in(g_wear.was.at(p->cat), i.h)))
            continue;
        auto& since = fresh_since[i.h];
        if (since <= 0)
            since = g_now;
        if (g_now - since < 4.0) {
            waiting = true;  // a new piece: not put back over it before it has had its 4 s
            continue;
        }
        auto& v = g_wear.kinds[p->cat];
        if (wd_stack(p->cat)) {
            const auto pl = wd_places(i.h);
            if (!pl.empty())
                v.erase(std::remove_if(v.begin(), v.end(), [&](const Item& x) { return wd_share_place(wd_places(x.h), pl); }), v.end());
            v.push_back(i);
        } else
            v.assign(1, i);
        took = true;
        logf("wardrobe: %s chose %s (%s) in the game - kept", wd_who().c_str(), wd_label(*p).c_str(), wd::CATS[p->cat].name);
    }
    for (auto it = fresh_since.begin(); it != fresh_since.end();)
        it = contains(cur, it->first) ? std::next(it) : fresh_since.erase(it);
    if (took) {
        ++g_wd_gen;
        cc_touch();
        return;
    }
    if (waiting)
        return;
    // what was worn before is on again where the set gave a kind back: nothing more to keep for it
    bool done = false;
    for (auto it = g_wear.was.begin(); it != g_wear.was.end();) {
        const int k = it->first;
        const auto& was = it->second;
        const bool back = !g_wear.has(k) && !(bare && wd_cloth(k)) && std::all_of(was.begin(), was.end(), [&](const Item& x) { return contains(cur, x.h); }) &&
                          std::none_of(cur.begin(), cur.end(), [&](const Item& i) {
                              const wd::Piece* q = wd_find(i.h);
                              return q && q->cat == k && !wd_item_in(was, i.h);
                          });
        if (back)
            it = g_wear.was.erase(it), done = true;
        else
            ++it;
    }
    if (done)
        cc_touch();
    const auto want = wd_merge(wd_main_base(g_who_played, cur), eff, bare);
    {  // a look of the other sex: what the change of the set left on him comes off (wd_cross_left)
        auto left = left_due ? wd_cross_left(!bare && wd_cross_look(g_who_played), cur, want, g_wear, kept) : std::vector<uint32_t>{};
        if (!left.empty() && just_put) {  // still on after a put-on without them: the game keeps them on this body
            kept.insert(kept.end(), left.begin(), left.end());
            logf("wardrobe: %s's body keeps %s on though neither the look nor the set has it - left to the game until the next change", wd_who().c_str(),
                 wd_names(left).c_str());
            left.clear();
        }
        if (left.empty()) {
            left_due = false;
            if (wd_satisfied_but(cur, eff, bare, skip)) {
                fails = 0;
                g_wd_keep_done_at = g_now;
                return;
            }
        } else if (fails == 0)
            logf("wardrobe: %s left on %s by the change of the set - taken off with this put-on", wd_names(left).c_str(), wd_who().c_str());
    }
    if (std::any_of(answers.begin(), answers.end(), [&](const std::vector<Item>& a) { return wd_same(cur, a); })) {
        if (!answer_said) {  // what the game made of our put-on: not a change of the game's - never put on again for it
            answer_said = true;
            logf("wardrobe: %s wears what the game made of the set (%zu pieces) - not put on again until the body, the set, the look or the character changes",
                 wd_who().c_str(), cur.size());
        }
        g_wd_keep_done_at = g_now;
        return;
    }
    if (fails >= 3 && !tried_on.empty() && !wd_same(cur, tried_on)) {
        // given up, and the body now wears something new - not an answer to a put-on of ours (those returned above), not
        // what it wore at the last try: the game dressed it anew (a real event), so the set goes on again (review 12-11:
        // three refused or timed-out tries had stopped the keeper until the set, the look or the character changed)
        logf("wardrobe: %s was dressed anew by the game after the three tries - the set is put on again", wd_who().c_str());
        fails = 0;
    }
    if (fails >= 3) {  // the game keeps answering with something new: left until it dresses the body anew, or the set, the look, the character or a load changes
        g_wd_keep_done_at = g_now;
        held("three tries did not show it in full: put on again at the game's next re-dress or a change of the set, the look or the character");
        if (fails == 3)
            ++fails, logf("wardrobe: %s's set does not show in full after three tries - left until the game dresses the body anew or the set, the look or the character changes", wd_who().c_str());
        return;
    }
    std::string why;
    ++fails;  // counted until the set shows (wd_satisfied resets it)
    tried_on = cur;
    if (!g_wd_keep.ask(want, &why))
        logf("wardrobe: %s's set was refused by the game (%s)", wd_who().c_str(), why.c_str());
    else {
        asked = want;
        asked_on = me;
    }
}
