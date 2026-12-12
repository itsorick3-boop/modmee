// ------------------------------------------------------------------------------------------------
// dressgate.inc - the game's own dressing of the played character, caught where it happens.
// Owner 12-09: "make it so buying items in shops works properly, right now while shopping items it changes back to
// Jason/Lucia, and not all the clothes changes apply and stick" - in every situation: the wardrobe, shopping, sleeping,
// cutscenes.
//
// Before this, the mod looked at the played character now and then (every 0.75 s / 1 s) and put the look and the
// wardrobe set back after the game had changed them: in a shop every preview showed Jason's or Lucia's own head for a
// second or two, and the set was laid over the shop's piece again (the piece "did not stick").
//
// Now: every time the game dresses a ped that exists it goes through one routine (0x2778520: rcx the ped, rdx the
// outfit it asks for; 6 callers, the dress wrapper 0x19e4e60 among them). A small permanent stub at its start calls
// this core first. When the ped is the played character and the outfit is the game's own (a shop's preview or a
// purchase, the wardrobe, a bed, a cut, a mission), the outfit is read, and what the character wears with it is worked
// out by the very rules the look machines use (ol_want for Jason's whole look, want_from for Lucia's, the wardrobe set
// laid over it): the person's head and body stay, the game's clothes stay. That outfit is put together on the spot with
// the game's own outfit routines, the same ones the mod's put-ons use, and handed to the game in place of its own: the
// character never shows their own head for a frame, and nothing has to be put right afterwards.
// Whatever is not sure leaves the game's outfit as it is (another thread, a piece refused, the game's own checks on the
// outfit not passed): the look machines then put it right as before.
//
// The wardrobe set and the game's own choices: a kind of the set gives way where the game's outfit shows something new
// in it (not the set's piece, not what the game showed there when the kind was last picked: WearSet::base): a shop's
// piece, the wardrobe's, a cutscene's. Where the game shows its usual pieces again (the shop left without buying, the
// cutscene over), the set is back. A purchase stays because the game itself keeps it from then on. Jewellery, makeup and
// tattoos (several at once): the game's new ones go on beside the set's.
// The game routines and the outfit layout were read from the 1.0.2.1 code; the composer's order of calls follows what
// the game's own request routine (0x27993D0, the mod's internal_request) does. Credit for first mapping the dress
// routine and the composer: the protagonist-swap mod (Sweet-Victory, GPL-3.0); no code of it is used here.
// ------------------------------------------------------------------------------------------------
const Site S_APPLY_OUTFIT{0x02778520, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xec, 0x08, 0x01, 0x00, 0x00}};
const Site S_RECORD_OF{0x02778940, {0x56, 0x57, 0x53, 0x48, 0x83, 0xec, 0x30, 0x48, 0x8d, 0x74, 0x24, 0x28, 0x48, 0x89, 0xca, 0x48}};
const Site S_C_ALLOC{0x01AD8D40, {0x56, 0x57, 0x53, 0x48, 0x83, 0xec, 0x20, 0x48, 0x89, 0xce, 0x48, 0x8d, 0x0d, 0x67, 0xcd, 0xdb}};
const Site S_C_RELEASE{0x01AD8A70, {0x56, 0x48, 0x83, 0xec, 0x20, 0x89, 0xce, 0x48, 0x8d, 0x0d, 0x3a, 0xd0, 0xdb, 0x05, 0xe8, 0xbd}};
const Site S_C_CLEAR{0x027750B0, {0x56, 0x48, 0x83, 0xec, 0x20, 0x89, 0xce, 0x48, 0x8d, 0x0d, 0xfa, 0x09, 0x12, 0x05, 0xe8, 0x7d}};
const Site S_C_ADD{0x01D8E120, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xec, 0x28}};
const Site S_C_ADD_LOOK{0x02775560, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xec, 0xb8}};
const Site S_MASK_OK{0x055B1FC0, {0x89, 0xc8, 0xf6, 0xc2, 0x08, 0x75, 0x1b, 0xf6, 0xc2, 0x04, 0x75, 0x08, 0xf6, 0xc2, 0x02, 0x75}};
constexpr size_t GT_PATCH_LEN = 19;  // 8 pushes + sub rsp,108h: whole instructions, nothing position-dependent
constexpr uint64_t GT_HOOK_MAGIC = 0x314745454D444F4DULL;  // "MODMEEG1"

// the four argument registers as the stub keeps them; the routine's own stack arguments lie above them
struct GtRegs {
    uint64_t r9, r8, rdx, rcx;
};
struct GtHook {
    uint64_t magic;
    uint64_t target;
    void* volatile cb;   // void (*)(GtRegs*), or null
    volatile LONG busy;  // threads inside the callback
    uint32_t installed;
    uint8_t saved[24];   // the routine's first bytes
    uint64_t tramp;      // address of tramp_code (for the stub's indirect jump)
    RUNTIME_FUNCTION rf;
    uint8_t unwind[16];
    uint8_t stub[0x60];
    uint8_t tramp_code[0x40];
};
GtHook* g_gt_hook = nullptr;
// The stub: keeps the argument registers, calls the callback with them (it may give rdx another outfit), puts them
// back and goes on into the routine (its own first instructions, then a jump behind them). Nothing of the caller's
// stack changes, so the routine finds its stack arguments where they were.
void gt_hook_build(GtHook* h, uintptr_t target)
{
    memset(h, 0, sizeof *h);
    h->magic = GT_HOOK_MAGIC;
    h->target = target;
    memcpy(h->saved, reinterpret_cast<const void*>(target), GT_PATCH_LEN);
    uint8_t* t = h->tramp_code;
    memcpy(t, h->saved, GT_PATCH_LEN);
    t += GT_PATCH_LEN;
    st_emit(t, {0xFF, 0x25, 0, 0, 0, 0});
    const uint64_t back = target + GT_PATCH_LEN;
    memcpy(t, &back, 8);
    h->tramp = reinterpret_cast<uint64_t>(h->tramp_code);
    uint8_t* p = h->stub;
    st_emit(p, {0x51, 0x52, 0x41, 0x50, 0x41, 0x51, 0x48, 0x83, 0xEC, 0x28});  // push rcx; push rdx; push r8; push r9; sub rsp,28h
    st_emit(p, {0xF0, 0xFF, 0x05});                                          // lock inc [busy]
    st_rel(p, &h->busy);
    st_emit(p, {0x48, 0x8B, 0x05});  // mov rax,[cb]
    st_rel(p, &h->cb);
    st_emit(p, {0x48, 0x85, 0xC0, 0x74, 0x07, 0x48, 0x8D, 0x4C, 0x24, 0x28, 0xFF, 0xD0});  // test rax,rax; jz +7; lea rcx,[rsp+28h]; call rax
    st_emit(p, {0xF0, 0xFF, 0x0D});                                                      // lock dec [busy]
    st_rel(p, &h->busy);
    st_emit(p, {0x48, 0x83, 0xC4, 0x28, 0x41, 0x59, 0x41, 0x58, 0x5A, 0x59});  // add rsp,28h; pop r9; pop r8; pop rdx; pop rcx
    st_emit(p, {0xFF, 0x25});                                                  // jmp [tramp]
    st_rel(p, &h->tramp);
    // unwind data for the stub's frame: push rcx, rdx, r8, r9, then 28h
    const uint8_t uw[16] = {0x01, 10, 5, 0x00, 10, 0x42, 6, 0x90, 4, 0x80, 2, 0x20, 1, 0x10, 0, 0};
    memcpy(h->unwind, uw, sizeof uw);
    const auto base = reinterpret_cast<uintptr_t>(h);
    h->rf.BeginAddress = static_cast<DWORD>(reinterpret_cast<uintptr_t>(h->stub) - base);
    h->rf.EndAddress = static_cast<DWORD>(reinterpret_cast<uintptr_t>(p) - base);
    h->rf.UnwindData = static_cast<DWORD>(reinterpret_cast<uintptr_t>(h->unwind) - base);
}
GtHook* gt_hook_find()
{
    char v[40] = {};
    if (!GetEnvironmentVariableA("MODMEE_DRESS_HOOK", v, sizeof v))
        return nullptr;
    const auto a = static_cast<uintptr_t>(_strtoui64(v, nullptr, 16));
    GtHook probe{};
    if (a < 0x10000 || !readable(a, sizeof(GtHook)) || !safe_read(a, &probe, sizeof probe) || probe.magic != GT_HOOK_MAGIC ||
        probe.target != g_base + S_APPLY_OUTFIT.rva)
        return nullptr;
    return reinterpret_cast<GtHook*>(a);
}
// Puts the stub in place (once per game run; an earlier core build's stub is used again). "" or why not.
std::string gt_hook_install()
{
    if (!g_gt_hook)
        g_gt_hook = gt_hook_find();
    if (g_gt_hook && g_gt_hook->installed) {
        uint8_t now[2] = {};
        if (!safe_read(g_base + S_APPLY_OUTFIT.rva, now, 2) || now[0] != 0xFF || now[1] != 0x25)
            return "the dress routine's jump to the stub is gone";
        return "";
    }
    if (!site_ok(S_APPLY_OUTFIT))
        return "the dress routine is not what this build expects (another mod may have changed it)";
    const uintptr_t target = g_base + S_APPLY_OUTFIT.rva;
    if (!g_gt_hook) {
        auto* h = static_cast<GtHook*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!h)
            return "no memory for the stub";
        gt_hook_build(h, target);
        FlushInstructionCache(GetCurrentProcess(), h, 0x1000);
        if (!RtlAddFunctionTable(&h->rf, 1, reinterpret_cast<DWORD64>(h)))
            logf("dress gate: could not register the stub's unwind data (continuing)");
        char v[40];
        snprintf(v, sizeof v, "%llx", static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(h)));
        SetEnvironmentVariableA("MODMEE_DRESS_HOOK", v);
        g_gt_hook = h;
    }
    uint8_t jmp[GT_PATCH_LEN];
    memset(jmp, 0x90, sizeof jmp);
    jmp[0] = 0xFF;
    jmp[1] = 0x25;
    jmp[2] = jmp[3] = jmp[4] = jmp[5] = 0;
    const uint64_t to = reinterpret_cast<uint64_t>(g_gt_hook->stub);
    memcpy(jmp + 6, &to, 8);
    int r = -2;
    for (int tries = 0; tries < 20 && r == -2; ++tries)
        r = st_patch_code(target, jmp, sizeof jmp, GT_PATCH_LEN);
    if (r < 0)
        return r == -1 ? "could not list the threads" : r == -2 ? "a thread stayed inside the routine's first bytes" : "could not make the code writable";
    g_gt_hook->installed = 1;
    logf("dress gate: hook in place at %p (stub %p, %d threads held for the write)", reinterpret_cast<void*>(target), static_cast<void*>(g_gt_hook->stub), r);
    return "";
}
void gt_cb(GtRegs* r);
void gt_hook_attach()
{
    if (g_gt_hook && g_gt_hook->installed)
        InterlockedExchangePointer(&g_gt_hook->cb, reinterpret_cast<void*>(&gt_cb));
}
// Clears the callback and waits until no thread is inside it (needed before this DLL is replaced).
void gt_hook_detach()
{
    if (!g_gt_hook && g_base)
        g_gt_hook = gt_hook_find();
    if (!g_gt_hook)
        return;
    InterlockedExchangePointer(&g_gt_hook->cb, nullptr);
    for (int i = 0; i < 2000 && g_gt_hook->busy > 0; ++i)
        Sleep(1);
}

// ---- The game's outfit routines, called directly (the natives cannot be used inside the game's own call)
using GtAlloc = void (*)(uint32_t*, uint8_t*, uint8_t);
using GtOnState = void (*)(uint32_t);
using GtAdd = uint8_t (*)(const uint32_t*, uint32_t, uint8_t, uint8_t);
using GtAddLook = uint8_t (*)(uint32_t, const uint8_t*, uint8_t, uint8_t);
using GtLookup = uintptr_t (*)(uint32_t);
using GtLock = void (*)(uintptr_t);
using GtRecordOf = uintptr_t (*)(const uint8_t*);
using GtMaskOk = uint8_t (*)(uint8_t, uint8_t);
using GtRequest = bool (*)(uint32_t, int32_t, const uint64_t*, const uint64_t*);
bool g_gt_sites = false;  // every routine the gate calls is the 1.0.2.1 code
bool gt_sites_ok()
{
    for (const Site* s : {&S_APPLY_OUTFIT, &S_RECORD_OF, &S_C_ALLOC, &S_C_RELEASE, &S_C_CLEAR, &S_C_ADD, &S_C_ADD_LOOK, &S_MASK_OK, &S_OUTFIT_LOOKUP,
                          &S_LOCK_ENTER, &S_LOCK_LEAVE, &S_OUTFIT_REQUEST})
        if (s != &S_APPLY_OUTFIT && !site_ok(*s))
            return false;
    return true;
}
constexpr uint32_t GT_MAX = 255;
// The pieces of an outfit the game asks for: put into an empty state of ours and read back (raw: no C++ objects here).
bool gt_read_raw(const uint8_t* look, Item* out, uint32_t* n)
{
    const auto enter = reinterpret_cast<GtLock>(g_base + S_LOCK_ENTER.rva);
    const auto leave = reinterpret_cast<GtLock>(g_base + S_LOCK_LEAVE.rva);
    const auto alloc = reinterpret_cast<GtAlloc>(g_base + S_C_ALLOC.rva);
    const auto release = reinterpret_cast<GtOnState>(g_base + S_C_RELEASE.rva);
    const auto clear = reinterpret_cast<GtOnState>(g_base + S_C_CLEAR.rva);
    const auto add_look = reinterpret_cast<GtAddLook>(g_base + S_C_ADD_LOOK.rva);
    const auto lookup = reinterpret_cast<GtLookup>(g_base + S_OUTFIT_LOOKUP.rva);
    const uintptr_t lock = g_base + RVA_OUTFIT_LOCK;
    volatile bool locked = false;
    volatile uint32_t state = 0;
    *n = 0;
    __try {
        enter(lock);
        locked = true;
        uint32_t s = 0;
        uint8_t reused = 0;
        alloc(&s, &reused, 1);
        bool ok = false;
        if (s && s != 0xFFFFFFFFu && (s & 0xFFFF) != 0xFFFF) {
            state = s;
            clear(s);
            add_look(s, look, 0, 0);
            const uintptr_t e = lookup(s);
            uint32_t cnt = 0;
            uintptr_t pairs = 0;
            if (e > 0x10000 && rd(e + OUTFIT_ITEM_COUNT, cnt) && rd(e + OUTFIT_ITEMS, pairs) && cnt <= GT_MAX && (cnt == 0 || pairs > 0x10000)) {
                ok = cnt == 0 || safe_read(pairs, out, cnt * sizeof(Item));
                if (ok)
                    *n = cnt;
            }
            clear(s);
            release(s);
            state = 0;
        }
        leave(lock);
        locked = false;
        return ok;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        __try {
            if (state) {
                clear(state);
                release(state);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        if (locked) {
            __try {
                leave(lock);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
        }
        *n = 0;
        return false;
    }
}
// An outfit of the pieces, put together by the game's own routines in a state of ours and asked for (files) as the
// mod's put-ons are: its 12 bytes, as the dress routine takes them. 1 made, 0 failed, -1 a piece refused (raw).
int gt_make_raw(const Item* items, uint32_t n, uint8_t* look12, uint32_t* state_out, uint32_t* refused_at)
{
    const auto enter = reinterpret_cast<GtLock>(g_base + S_LOCK_ENTER.rva);
    const auto leave = reinterpret_cast<GtLock>(g_base + S_LOCK_LEAVE.rva);
    const auto alloc = reinterpret_cast<GtAlloc>(g_base + S_C_ALLOC.rva);
    const auto release = reinterpret_cast<GtOnState>(g_base + S_C_RELEASE.rva);
    const auto clear = reinterpret_cast<GtOnState>(g_base + S_C_CLEAR.rva);
    const auto add = reinterpret_cast<GtAdd>(g_base + S_C_ADD.rva);
    const auto lookup = reinterpret_cast<GtLookup>(g_base + S_OUTFIT_LOOKUP.rva);
    const auto request = reinterpret_cast<GtRequest>(g_base + S_OUTFIT_REQUEST.rva);
    const uintptr_t lock = g_base + RVA_OUTFIT_LOCK;
    volatile bool locked = false;
    volatile uint32_t state = 0;
    *state_out = 0;
    __try {
        enter(lock);
        locked = true;
        uint32_t s = 0;
        uint8_t reused = 0;
        alloc(&s, &reused, 1);
        if (!s || s == 0xFFFFFFFFu || (s & 0xFFFF) == 0xFFFF) {
            leave(lock);
            locked = false;
            return 0;
        }
        state = s;
        clear(s);
        for (uint32_t i = 0; i < n; ++i) {
            const uint32_t pair[2] = {items[i].h, items[i].v};
            if (!add(pair, s, 0, 0)) {
                *refused_at = i;
                clear(s);
                release(s);
                state = 0;
                leave(lock);
                locked = false;
                return -1;
            }
        }
        leave(lock);
        locked = false;
        // the game's own request routine: works the outfit out, makes its record and asks for its files
        const uint64_t done[4] = {}, failed[4] = {};
        if (!request(s, OWNER_SCRIPT, done, failed)) {
            enter(lock);
            locked = true;
            clear(s);
            release(s);
            state = 0;
            leave(lock);
            locked = false;
            return 0;
        }
        enter(lock);
        locked = true;
        const uintptr_t e = lookup(s);
        const bool got = e > 0x10000 && safe_read(e, look12, 12);
        leave(lock);
        locked = false;
        if (!got) {
            enter(lock);
            locked = true;
            clear(s);
            release(s);
            state = 0;
            leave(lock);
            locked = false;
            return 0;
        }
        *state_out = s;
        return 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (!locked) {
            __try {
                enter(lock);
                locked = true;
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
        }
        __try {
            if (state) {
                clear(state);
                release(state);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        if (locked) {
            __try {
                leave(lock);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
        }
        *state_out = 0;
        return 0;
    }
}
void gt_release_raw(uint32_t s)
{
    const auto enter = reinterpret_cast<GtLock>(g_base + S_LOCK_ENTER.rva);
    const auto leave = reinterpret_cast<GtLock>(g_base + S_LOCK_LEAVE.rva);
    const auto release = reinterpret_cast<GtOnState>(g_base + S_C_RELEASE.rva);
    const auto clear = reinterpret_cast<GtOnState>(g_base + S_C_CLEAR.rva);
    const uintptr_t lock = g_base + RVA_OUTFIT_LOCK;
    volatile bool locked = false;
    __try {
        enter(lock);
        locked = true;
        clear(s);
        release(s);
        leave(lock);
        locked = false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (locked) {
            __try {
                leave(lock);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
        }
    }
}
// The dress routine's own first checks, made on our outfit before it is handed over (else the routine would refuse it
// and the game's own change would be lost): its record is there, its kind fits the record, the caller's token matches.
// 1 fits; 0 no record; -1 kind; -2 token; -3 fault (raw).
int gt_fits_raw(const uint8_t* look12, uint64_t token, uint64_t* rec_token)
{
    const auto record_of = reinterpret_cast<GtRecordOf>(g_base + S_RECORD_OF.rva);
    const auto mask_ok = reinterpret_cast<GtMaskOk>(g_base + S_MASK_OK.rva);
    __try {
        const uintptr_t rec = record_of(look12);
        if (rec < 0x10000)
            return 0;
        uint8_t b39 = 0;
        uint64_t tok = 0;
        if (!rd(rec + 0x39, b39) || !rd(rec + 0x3D8, tok))
            return 0;
        *rec_token = tok;
        if (!(mask_ok(b39, look12[10]) & 1))
            return -1;
        if (tok != token)
            return -2;
        return 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -3;
    }
}

int gt_rec39_raw(const uint8_t* look12)  // the record's byte 0x39 of an outfit (-1: no record)
{
    const auto record_of = reinterpret_cast<GtRecordOf>(g_base + S_RECORD_OF.rva);
    __try {
        const uintptr_t rec = record_of(look12);
        uint8_t b = 0;
        return rec > 0x10000 && rd(rec + 0x39, b) ? b : -1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -2;
    }
}
std::string gt_hex(const uint8_t* p, int n)
{
    std::string s;
    char b[4];
    for (int i = 0; i < n; ++i) {
        snprintf(b, sizeof b, "%02x", p[i]);
        s += b;
        if (i % 4 == 3 && i + 1 < n)
            s += ' ';
    }
    return s;
}
// ---- What the game asks for, and what the played character wears with it
// The mod's ticks run on several of the game's threads, one after another (12-09 log: the tick moved between 3 threads
// within 0.1 s), and the game may dress the player on any of them. The tick holds this lock while it runs; the gate
// only works when it can take it at once (else the game's outfit is left as it is and the look machines put it right).
SRWLOCK g_gt_mx = SRWLOCK_INIT;
std::atomic<DWORD> g_gt_mx_owner{0};   // the thread holding it for a tick (0: none)
std::atomic<DWORD> g_gt_inside_tid{0};  // the thread inside the gate's own work (its tick waits for nothing then)
std::atomic<uint32_t> g_gt_busy{0};    // the game dressed the player while the mod's tick ran
bool g_gt_on = false;                  // the hook is in and the callback attached
bool g_gt_test = false;                // test only: the put-on now under way counts as the game's own
std::atomic<uint32_t> g_gt_own_seen{0}, g_gt_faults{0}, g_gt_calls{0};
uint32_t g_gt_done = 0, g_gt_left = 0, g_gt_failed = 0, g_gt_said = 0;
// The game's last outfit for a character (its own idea of what they wear): from the dress routine, or read off the
// body when nothing of the game's was seen (a start, a load the gate did not see)
struct GtGame {
    std::vector<Item> pieces;
    bool from_game = false;  // asked for by the game itself (not read off the body)
    double at = 0;
    uint32_t gen = 0;
};
std::map<uint32_t, GtGame> g_gt_game;
uint32_t g_gt_game_gen = 0;
// Outfits of ours, put together and asked for (files loading or in). The dress routine takes an outfit only once its
// files are in (its record's byte 39 holds the parts loaded; 12-09: ours had 0 right after it was asked for, the
// game's own 15 a tenth of a second later). So: the one on the played character now (cur) is kept ready - the game's
// next re-dress with the same outfit (a bed, a cutscene's end, a shop left) is answered with it at once - and a new one
// (a shop's preview) is put together and asked for at once; till its files are in, the game gets the one on now
// (nothing on the body changes), and the new one goes on from the mod's tick as soon as they are (pend).
struct GtOut {
    uint32_t state = 0;
    uint8_t look[16] = {};
    std::vector<Item> want;
    double used = 0;
    uint32_t who = 0;        // the main character the gate last answered the game with it for (0: never)
    std::vector<Item> game;  // ... and the game's own outfit it stood for then (gt_out_near)
};
std::vector<GtOut> g_gt_outs;
int g_gt_cur = -1;   // the outfit on the played one now (-1: not known)
int g_gt_pend = -1;  // the outfit to put on as soon as its files are in (-1: none)
uint32_t g_gt_pend_gen = 0;  // counted up each time the waiting outfit went on (gt_handles: waiting for it again is a new wait)
double g_gt_pend_at = 0, g_gt_own_at = -100;  // when the pend was asked for; when the mod itself last dressed the played one
std::atomic<bool> g_gt_own_far{false};        // the mod dressed the played one outside its tick: the outfit on now is not known
// (12-10, "suddenly you see Lucia again for a few frames") The game dressed the played one while a tick of the mod's ran
// on another thread: the gate could not answer, the game's own outfit (her own head) went on and stayed till the look
// machines' next round a second later - 31 to 37 times a session in the log. Now the gate waits a moment for the tick
// (gt_lock_wait), and what still slips through is marked here: the tick puts ours on at once (gt_missed_me).
std::atomic<uint32_t> g_gt_me_missed{0};  // the number of the tick it happened in, + 1 (0: nothing missed)
// ... with the game's own outfit of that re-dress, read on the game's thread where the game keeps it (gt_miss_note): the
// tick takes it as the gate would have. Without it the played one's set was laid over what the game showed before - a
// piece just bought in a kind the set picks was not seen as the game's new choice, and the set's piece went over it
// (review, 12-10). Its own small lock: held for the copy alone, never together with another one.
// The note is the game's newest outfit only while the gate has answered no re-dress of the played one since the note's
// read began (g_gt_seen_seq) and while it is fresh (under a second: a load in between has its own reading) - else the
// tick drops it and the outfit the gate saw stands (third review: an old note went over a newer outfit).
SRWLOCK g_gt_miss_mx = SRWLOCK_INIT;
Item g_gt_miss_items[GT_MAX];
uint32_t g_gt_miss_n = 0, g_gt_miss_who = 0, g_gt_miss_seq = 0;  // under the small lock
uint64_t g_gt_miss_ms = 0;                                      // ... when it was read (GetTickCount64)
std::atomic<uint32_t> g_gt_seen_seq{0};  // re-dresses of the played one the gate answered, counted (gt_body)
std::atomic<uint32_t> g_gt_tick_no{0};    // the mod's ticks, counted
uint32_t g_gt_waited = 0, g_gt_me_put = 0;  // re-dresses answered after a wait for the tick; missed ones put right from the tick
uint32_t g_gt_miss_old = 0;                 // ... whose note of the game's outfit was not the newest any more (dropped)
alignas(16) uint8_t g_gt_slots[8][16];
uint32_t g_gt_slot = 0;
struct GtRepeat {
    uint8_t look[12];
    int n;
    double first, quiet_until;
};
std::vector<GtRepeat> g_gt_rep;  // the game asking for the same outfit again and again: left to it for a while
std::vector<Item> g_gt_test_last;  // the last test outfit ("gate test ..."): no baseline is taken from it
// Copies of the played character that the game makes (12-09 17:08, seen live in a clothes shop: the shop hides the player
// - visible 0, by its script - and shows every preview on a stand-in of the same model 1.3 m away; cutscenes and the
// pause menu's character page show copies too). Each copy gets what the played one would wear with the outfit the game
// gives the copy: the look stays, the game's own choices win in their kinds, the set everywhere else.
struct GtCopy {
    uintptr_t ptr = 0;
    vise::NativeHandle h{};  // taken on the mod's tick (invalid till then)
    int cur = -1, pend = -1;  // ours on it now; ours waiting for its files
    double pend_at = 0, seen = 0;
    uint32_t done = 0;
};
std::vector<GtCopy> g_gt_copies;
std::atomic<uintptr_t> g_gt_copy_missed{0};  // a copy the game dressed while the mod's tick ran (the gate could not answer)
// Changed people of the world (a look or a wardrobe set saved in the editor, creator.inc): every outfit the game gives
// them gets the chosen person's head, skin, hair and body and their set before it goes on - a cutscene's, an activity's, a
// mission's, a change of clothes. Their clothes stay the game's. Only people the mod's tick has checked as adults (fail
// closed): anyone it has not checked yet, or an outfit with pieces it has not read yet, is left to the tick.
struct GtPerson {
    uintptr_t ptr = 0;
    uint64_t lo = 0, model = 0;
    int cur = -1, pend = -1;  // ours on them now; ours waiting for its files
    double pend_at = 0, seen = 0;
    uint32_t done = 0;
};
std::vector<GtPerson> g_gt_people;
GtPerson* gt_person_of(uintptr_t ped, uint64_t lo, uint64_t model, bool add)
{
    for (auto& x : g_gt_people)
        if (x.ptr == ped) {
            if (x.lo != lo && lo) {  // the slot holds someone else now
                if (!add)
                    return nullptr;
                x = GtPerson{};
                x.ptr = ped, x.lo = lo, x.model = model, x.seen = g_now;
            }
            return &x;
        }
    if (!add || g_gt_people.size() >= 16)
        return nullptr;
    g_gt_people.push_back(GtPerson{});
    auto& x = g_gt_people.back();
    x.ptr = ped, x.lo = lo, x.model = model, x.seen = g_now;
    return &x;
}
GtCopy* gt_copy_of(uintptr_t ped, bool add)
{
    for (auto& c : g_gt_copies)
        if (c.ptr == ped)
            return &c;
    if (!add || g_gt_copies.size() >= 8)
        return nullptr;
    g_gt_copies.push_back(GtCopy{});
    g_gt_copies.back().ptr = ped;
    g_gt_copies.back().seen = g_now;
    return &g_gt_copies.back();
}
// an outfit of ours that is on someone now or waiting for its files: never given back
bool gt_out_busy(int i)
{
    if (i == g_gt_cur || i == g_gt_pend)
        return true;
    for (const auto& c : g_gt_copies)
        if (i == c.cur || i == c.pend)
            return true;
    for (const auto& c : g_gt_people)
        if (i == c.cur || i == c.pend)
            return true;
    return false;
}
// Who a ped is, by its model (the model record at ped+0x20, as the game's model map has it): the played character
// switched (the character wheel) is never dressed as the one played a tick before.
uintptr_t g_gt_arch_jason = 0, g_gt_arch_lucia = 0, g_gt_arch_lucia2 = 0;  // Lucia: her story model, and "player_lucia" if it differs
uint32_t gt_who_of(uintptr_t ped)
{
    uintptr_t a = 0;
    if (!rd(ped + 0x20, a) || !a)
        return 0;
    return a == g_gt_arch_jason ? PERSCHAR_JASON : a == g_gt_arch_lucia || a == g_gt_arch_lucia2 ? PERSCHAR_LUCIA : 0;
}
bool g_gt_inside = false;  // the gate's own work is under way on this thread (no second one inside it)

bool gt_active(uint32_t who) { return g_gt_on && who && g_gt_game.count(who) != 0; }
// the clothes of the game's last own outfit for a main character (other_look.inc: the way back from a look of the other sex)
std::vector<Item> gt_game_cloth(uint32_t who)
{
    std::vector<Item> v;
    const auto it = g_gt_game.find(who);
    if (it != g_gt_game.end())
        for (const auto& i : it->second.pieces)
            if (ol_clothing(i.h))
                v.push_back(i);
    return v;
}
// a kind and the kinds it shares a body place with: a one-piece and tops or bottoms, the outer tops among themselves
// (t-shirt, shirt, sweatshirt, hoodie, jacket, vest: the game's outfit decides the layers), the bottoms among themselves
// (12-09 17:16, live in a shop: swim shorts the game put on stayed under the set's track pants - pants and shorts are
// two kinds), a hat and a helmet
inline bool gt_outer_top(int k) { return k >= 0 && k <= 5; }
inline bool gt_bottom(int k) { return k >= 10 && k <= 14; }
bool gt_related(int k, int k2)
{
    return k2 == k || (wd_full_body(k) && wd_top_bottom(k2)) || (wd_top_bottom(k) && wd_full_body(k2)) || (gt_outer_top(k) && gt_outer_top(k2)) ||
           (gt_bottom(k) && gt_bottom(k2)) || (k == 17 && k2 == 18) || (k == 18 && k2 == 17);
}
bool gt_in_related(int k, uint32_t h)
{
    for (int k2 = 0; k2 < WD_N; ++k2)
        if (gt_related(k, k2) && wd_in_kind(k2, h))
            return true;
    return false;
}
// A piece the game itself chose for them (a shop's, the wardrobe's, a cutscene's), not their own head and body and not a
// look's piece: Jason with a whole look - his clothes (his face and hair are the look's); Lucia with the person's
// look - her clothes and the looks chosen in the game's shops; without a look - anything.
bool is_old(uint32_t h);
bool gt_choice_piece(uint32_t who, uint32_t h)
{
    if (who == PERSCHAR_JASON && g_ol.who == who && g_ol.st != OlState::Off)
        return ol_clothing(h) && !contains(g_ol.items, h);
    if (who == PERSCHAR_LUCIA && g_cfg.enabled) {
        if (contains(g_src_items, h) || is_old(h))
            return false;
        return is_wearable(h) || ol_clothing(h) || is_custom_look(h, look_sub(h));
    }
    return true;
}
// The set's kind k gives way to the game: its outfit shows a piece of its own choice in k (or a kind sharing k's
// places) that is neither the set's nor what the game showed there when k was last picked.
bool gt_steps_aside(uint32_t who, int k, const std::vector<Item>& game, const WearSet& w)
{
    if (wd_stack(k) && w.has(k))
        return false;  // several at once: the game's new ones go on beside the set's (wd_merge keeps them)
    const auto b = w.base.find(k);
    if (b == w.base.end())
        return false;  // no baseline yet (a set from before this build): the set as it is
    const auto mine = w.kinds.find(k);
    const auto was = w.was.find(k);
    for (const auto& g : game) {
        if (wd_item_in(b->second, g.h) || (mine != w.kinds.end() && wd_item_in(mine->second, g.h)) || (was != w.was.end() && wd_item_in(was->second, g.h)))
            continue;
        if (!gt_choice_piece(who, g.h) || !gt_in_related(k, g.h))
            continue;
        return true;
    }
    return false;
}
// While a copy of the played one is answered (gt_copy_body): the pieces of the copy's outfit that the played one's own
// outfit does not have - a shop's preview piece, a cutscene's costume. Each wins in its kind on the copy, base or not
// (12-11 live: a shop's stand-in got the same kept-ready outfit for every preview, so no preview showed).
std::vector<Item> g_gt_copy_new;
bool gt_copy_new_in(uint32_t who, int k, const WearSet& w)
{
    const auto mine = w.kinds.find(k);
    for (const auto& g : g_gt_copy_new)
        if (ol_clothing(g.h) && gt_choice_piece(who, g.h) && gt_in_related(k, g.h) && (mine == w.kinds.end() || !wd_item_in(mine->second, g.h)))
            return true;
    return false;
}
// The played one's set as it goes on now: without the kinds that give way to the game's own choices.
WearSet g_gt_eff;
const WearSet& gt_main_set(uint32_t who)
{
    const uint32_t mine = g_cc_who ? g_cc_who : PERSCHAR_LUCIA;
    if (!who || who != mine || g_wear.empty() || !gt_active(who))
        return g_wear;
    const auto& game = g_gt_game[who].pieces;
    std::vector<int> aside;
    for (const auto& [k, v] : g_wear.kinds)
        if (gt_steps_aside(who, k, game, g_wear) || gt_copy_new_in(who, k, g_wear))
            aside.push_back(k);
    for (const auto& [k, v] : g_wear.was)
        if (!g_wear.has(k) && gt_steps_aside(who, k, game, g_wear))
            aside.push_back(k);
    if (aside.empty())
        return g_wear;
    g_gt_eff = g_wear;
    for (int k : aside)
        g_gt_eff.kinds.erase(k), g_gt_eff.was.erase(k);
    return g_gt_eff;
}
// A kind picked (or taken off) in the editor: what the game shows in it and the kinds sharing its places joins its
// baseline - the pick wins over the game's choices there up to now, a later one of the game's wins over it. Joined, not
// replaced: under a piece of the set the body does not show the game's own piece, and that one must stay known.
void gt_note_pick(WearSet& w, int k, uint32_t who)
{
    if (k < 0 || k >= WD_N)
        return;
    std::vector<Item>& b = w.base[k];
    auto take = [&](const std::vector<Item>& from) {
        for (const auto& i : from)
            if (gt_in_related(k, i.h) && !wd_item_in(b, i.h) && b.size() < 120)
                b.push_back(i);
    };
    if (who && who == g_who_played && g_gt_game.count(who))
        take(g_gt_game[who].pieces);
    take(g_wd_seen);
}
// The game's own outfit seen for the first time with a set made before this build: its pieces are each kind's baseline.
void gt_base_fill(uint32_t who, const std::vector<Item>& game)
{
    const uint32_t mine = g_cc_who ? g_cc_who : PERSCHAR_LUCIA;
    if (who != mine || g_wear.empty())
        return;
    int n = 0;
    auto fill = [&](int k) {
        if (g_wear.base.count(k))
            return;
        std::vector<Item> b;
        for (const auto& i : game)
            if (gt_in_related(k, i.h) && !wd_item_in(b, i.h))
                b.push_back(i);
        g_wear.base[k] = std::move(b);
        ++n;
    };
    for (const auto& [k, v] : g_wear.kinds)
        fill(k);
    for (const auto& [k, v] : g_wear.was)
        fill(k);
    if (n) {
        cc_touch();
        logf("dress gate: the game's own outfit is the baseline of %d kinds of the set from now on (the set from before: a shop's new piece wins over it, the usual ones do not)", n);
    }
}
void gt_note_game(uint32_t who, std::vector<Item> pieces, bool from_game)
{
    GtGame& g = g_gt_game[who];
    g.pieces = std::move(pieces);
    g.from_game = from_game;
    g.at = g_now;
    g.gen = ++g_gt_game_gen;
    if (from_game)
        gt_base_fill(who, g.pieces);
}
// May the gate change what the game puts on the played one now? "" yes, else why not.
const char* gt_why_not(uint32_t who)
{
    if (!g_cfg.dress_gate)
        return "off in the ini";
    if (g_load_screen)
        return "a loading screen";
    if (g_cc.open || g_subj.on)
        return "the editor is open";
    if (un_manual_on())
        return "Naked is on";
    if (who != PERSCHAR_JASON && who != PERSCHAR_LUCIA)
        return "not Lucia or Jason";
    if (who == PERSCHAR_JASON && g_ol.who == who && ol_busy())
        return "his look is going on";
    if (who == PERSCHAR_JASON && g_ol.who == who && ol_on() && (g_ol.items.empty() || g_ol.kill))
        return "his look is not ready";
    if (who == PERSCHAR_LUCIA && g_cfg.enabled && (g_stage != Stage::Ready || g_src_items.empty()))
        return "her look is going on";
    return "";
}
std::vector<Item> want_from(const std::vector<Item>& lucia);
// What they wear with the game's outfit: their look machine's own rule, the set laid over it.
std::vector<Item> gt_want(uint32_t who, const std::vector<Item>& game)
{
    if (who == PERSCHAR_JASON && ol_on() && g_ol.who == who && !g_ol.items.empty())
        return ol_want(game, g_ol.items);
    if (who == PERSCHAR_LUCIA && g_cfg.enabled && g_stage == Stage::Ready && !g_src_items.empty())
        return want_from(game);
    return wd_on_main(game, who, false);
}
std::string gt_diff(const std::vector<Item>& from, const std::vector<Item>& to)
{
    std::string s;
    int n = 0;
    for (const auto& i : from)
        if (!contains(to, i.h) && n++ < 10) {
            char b[16];
            snprintf(b, sizeof b, " -%08x", i.h);
            s += b;
        }
    for (const auto& i : to)
        if (!contains(from, i.h) && n++ < 20) {
            char b[16];
            snprintf(b, sizeof b, " +%08x", i.h);
            s += b;
        }
    return s;
}
void gt_say(const char* fmt, ...)  // the gate's own lines: at most 400 a run, then one in 50
{
    if (++g_gt_said > 400 && g_gt_said % 50 != 0)
        return;
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    logf("dress gate: %s", buf);
}
int gt_out_find(const std::vector<Item>& want)
{
    for (size_t i = 0; i < g_gt_outs.size(); ++i)
        if (g_gt_outs[i].want.size() == want.size() && wd_same(g_gt_outs[i].want, want))
            return static_cast<int>(i);
    return -1;
}
int gt_out_of_look(const uint8_t* look12)
{
    for (size_t i = 0; i < g_gt_outs.size(); ++i)
        if (!memcmp(g_gt_outs[i].look, look12, 12))
            return static_cast<int>(i);
    return -1;
}
void gt_out_drop(size_t i)  // given back (on one of the game's threads only)
{
    gt_release_raw(g_gt_outs[i].state);
    g_gt_outs.erase(g_gt_outs.begin() + static_cast<long>(i));
    auto fix = [&](int& x) {
        if (x == static_cast<int>(i))
            x = -1;
        else if (x > static_cast<int>(i))
            --x;
    };
    fix(g_gt_cur);
    fix(g_gt_pend);
    for (auto& c : g_gt_copies)
        fix(c.cur), fix(c.pend);
    for (auto& c : g_gt_people)
        fix(c.cur), fix(c.pend);
}
// Put together and asked for: its index, or -1 (why in *why). At most 6 are kept: the least used goes first, never the
// one on now or the one waiting.
int gt_out_make(const std::vector<Item>& want, std::string* why)
{
    while (g_gt_outs.size() >= 6) {
        int lru = -1;
        for (size_t i = 0; i < g_gt_outs.size(); ++i)
            if (!gt_out_busy(static_cast<int>(i)) && (lru < 0 || g_gt_outs[i].used < g_gt_outs[static_cast<size_t>(lru)].used))
                lru = static_cast<int>(i);
        if (lru < 0)
            break;
        gt_out_drop(static_cast<size_t>(lru));
    }
    GtOut o;
    uint32_t bad = 0;
    const int made = gt_make_raw(want.data(), static_cast<uint32_t>(want.size()), o.look, &o.state, &bad);
    if (made != 1) {
        if (made < 0 && bad < want.size())
            wd_extra_refused(want[bad].h);  // a person's own piece of a wardrobe set: left out of the sets for a while, the rest goes on
        if (why) {
            char b[96];
            if (made < 0)
                snprintf(b, sizeof b, "a piece the game refuses now (%08x)", bad < want.size() ? want[bad].h : 0u);
            else
                snprintf(b, sizeof b, "it could not be put together");
            *why = b;
        }
        return -1;
    }
    o.want = want;
    o.used = g_now;
    g_gt_outs.push_back(std::move(o));
    return static_cast<int>(g_gt_outs.size()) - 1;
}
// An outfit of ours that can go on at once in place of one still loading: one the gate gave this very character for
// another outfit of the game's, to which the mod added exactly what it adds now, and with nothing in it of what the mod
// takes off now - only the game's own clothes differ (an outfit from before a change of the look or of the wardrobe set
// never passes: what the mod added then is not what it adds now). Its files in, never `not_this`. The one used last
// wins. -1: none.
int gt_out_near(const std::vector<Item>& want, const std::vector<Item>& game, uint32_t who, int not_this, uint64_t token)
{
    int best = -1;
    for (size_t i = 0; i < g_gt_outs.size(); ++i) {
        const GtOut& c = g_gt_outs[i];
        if (static_cast<int>(i) == not_this || !who || c.who != who || c.game.empty() || (best >= 0 && c.used <= g_gt_outs[static_cast<size_t>(best)].used))
            continue;
        bool ok = true;
        for (const auto& w : want)  // what the mod adds now: added then too
            if (!contains(game, w.h) && (!contains(c.want, w.h) || contains(c.game, w.h))) {
                ok = false;
                break;
            }
        if (ok)
            for (const auto& x : c.want)  // what the mod added then: added now too
                if (!contains(c.game, x.h) && (!contains(want, x.h) || contains(game, x.h))) {
                    ok = false;
                    break;
                }
        if (ok)
            for (const auto& g : game)  // what the mod takes off now: not in it
                if (!contains(want, g.h) && contains(c.want, g.h)) {
                    ok = false;
                    break;
                }
        uint64_t rec = 0;
        if (ok && gt_fits_raw(c.look, token, &rec) == 1)
            best = static_cast<int>(i);
    }
    return best;
}
// The game's own outfit went on the played one and the gate could not put ours in its place: the look machines look in
// `in` seconds, not at their next round (a second, or the many seconds between tries for a head)
void gt_kick_looks(double in)
{
    const uint32_t who = g_who_played;
    if (who == PERSCHAR_LUCIA && g_cfg.enabled && g_stage == Stage::Ready) {
        g_next = std::min(g_next, g_now + in);
        g_keep_next = std::min(g_keep_next, g_now + in);  // and whether the person's model is still in memory (keep_src)
    }
    if (who == PERSCHAR_JASON && g_ol.who == who && g_ol.st == OlState::On)
        g_ol.next = std::min(g_ol.next, g_now + in);
}
void gt_hand(GtRegs* r, const uint8_t* look12)  // the game's dress call gets this outfit in place of its own
{
    uint8_t* slot = g_gt_slots[g_gt_slot++ % 8];
    memcpy(slot, look12, 12);
    memset(slot + 12, 0, 4);
    r->rdx = reinterpret_cast<uint64_t>(slot);
}
// One request of the game's to dress the played character (the mod's tick not running: its lock is held).
void gt_body(GtRegs* r, const uint8_t* look, uintptr_t caller, uint64_t token)
{
    const uint32_t who = g_who_played;
    if (gt_who_of(r->rcx) != who)
        return;  // the ped is not (yet) the one the mod knows as played: a switch of character under way
    Item raw[GT_MAX];
    uint32_t n = 0;
    if (!gt_read_raw(reinterpret_cast<const uint8_t*>(r->rdx), raw, &n) || n == 0) {  // the game's own outfit, where it keeps it
        ++g_gt_failed;
        gt_say("the game's outfit %08x:%08x (asked from game+%llx) could not be read - left as it is", *reinterpret_cast<const uint32_t*>(look),
               *reinterpret_cast<const uint32_t*>(look + 4), static_cast<unsigned long long>(caller));
        return;
    }
    std::vector<Item> game(raw, raw + n);
    // one of the gate's own test outfits ("gate test ..."): seen as the game's, but no baseline is taken from it
    gt_note_game(who, game, !g_gt_test && !(g_gt_test_last.size() == game.size() && wd_same(g_gt_test_last, game)));
    g_gt_seen_seq.fetch_add(1);  // a re-dress missed before this one (gt_miss_note) is the older outfit from here on
    if (const char* why = gt_why_not(who); *why) {
        ++g_gt_left;
        gt_say("the game dresses %s (%u pieces, asked from game+%llx) - left as it is: %s", who == PERSCHAR_JASON ? "Jason" : "Lucia", n,
               static_cast<unsigned long long>(caller), why);
        return;
    }
    // note 7i: the editor closed a moment ago - the copy's list goes on her as it is (wd_keep_tick puts it on; this
    // re-dress follows our own put-on): the list itself is what she wears, never an older outfit of ours
    const bool exact = wd_exact_live(who);
    auto want = exact ? g_wd_exact.items : gt_want(who, game);
    if (want.empty() || want.size() > GT_MAX || wd_same(want, game)) {
        ++g_gt_left;
        gt_say("the game dresses %s (%u pieces, asked from game+%llx) - as the mod would: left as it is", who == PERSCHAR_JASON ? "Jason" : "Lucia", n,
               static_cast<unsigned long long>(caller));
        return;
    }
    // the same outfit of the game's asked for again and again within seconds: the game wants to see its own outfit
    // on the body - left to it for a minute, and the look machines put things right as before
    for (auto it = g_gt_rep.begin(); it != g_gt_rep.end();)
        it = g_now - it->first > 10.0 && g_now > it->quiet_until ? g_gt_rep.erase(it) : std::next(it);
    GtRepeat* rep = nullptr;
    for (auto& x : g_gt_rep)
        if (!memcmp(x.look, look, 12))
            rep = &x;
    if (!rep && g_gt_rep.size() < 64) {
        g_gt_rep.push_back(GtRepeat{{}, 0, g_now, 0});
        memcpy(g_gt_rep.back().look, look, 12);
        rep = &g_gt_rep.back();
    }
    if (rep) {
        if (g_now < rep->quiet_until) {
            ++g_gt_left;
            return;
        }
        if (++rep->n > 8 && g_now - rep->first < 10.0) {
            rep->quiet_until = g_now + 60.0;
            ++g_gt_left;
            gt_say("the game asked for the same outfit of its own %d times in %.1f s - left to it for a minute (the look machines put it right as before)", rep->n,
                   g_now - rep->first);
            return;
        }
    }
    const char* name = who == PERSCHAR_JASON ? "Jason" : "Lucia";
    int hit = gt_out_find(want);
    const bool fresh = hit < 0;
    std::string why;
    if (hit < 0)
        hit = gt_out_make(want, &why);
    if (hit < 0) {
        ++g_gt_failed;
        g_gt_cur = -1;
        gt_kick_looks(0.1);
        gt_say("the game dresses %s (%u pieces, asked from game+%llx): our outfit - %s - left as it is", name, n, static_cast<unsigned long long>(caller), why.c_str());
        return;
    }
    GtOut& o = g_gt_outs[static_cast<size_t>(hit)];
    o.used = g_now;
    o.who = who, o.game = game;  // what it stands for (gt_out_near)
    uint64_t rec_token = 0;
    const int fits = gt_fits_raw(o.look, token, &rec_token);
    if (fits == 1) {  // ours is in: handed over in place of the game's
        gt_hand(r, o.look);
        g_gt_cur = hit;
        if (g_gt_pend == hit)
            g_gt_pend = -1, ++g_gt_pend_gen;
        ++g_gt_done;
        gt_say("the game dresses %s in its outfit %08x:%08x (%u pieces, asked from game+%llx) - given ours %08x:%08x instead (%zu pieces%s):%s", name,
               *reinterpret_cast<const uint32_t*>(look), *reinterpret_cast<const uint32_t*>(look + 4), n, static_cast<unsigned long long>(caller),
               *reinterpret_cast<const uint32_t*>(o.look), *reinterpret_cast<const uint32_t*>(o.look + 4), want.size(), fresh ? ", new" : ", kept ready",
               gt_diff(game, want).c_str());
        return;
    }
    if (fits == -2 || fits == 0 || fits == -3) {  // not the loading: the dress routine would not take ours at all
        ++g_gt_failed;
        g_gt_cur = -1;
        gt_kick_looks(0.1);
        gt_say("the game dresses %s: our outfit %s does not pass the dress routine's checks (%s; token %llx, its record's %llx) - left as it is", name,
               gt_hex(o.look, 12).c_str(), fits == 0 ? "no record" : fits == -2 ? "token" : "fault", static_cast<unsigned long long>(token),
               static_cast<unsigned long long>(rec_token));
        return;
    }
    // ours is still loading: it goes on from the tick as soon as its files are in; till then the game gets the one on now
    g_gt_pend = hit;
    g_gt_pend_at = g_now;
    if (exact) {  // (note 7i) no outfit of ours from before the close in between: the game's own goes on until the list is in
        g_gt_cur = -1;
        ++g_gt_left;
        gt_say("the game dresses %s in its outfit %08x:%08x (%u pieces, asked from game+%llx) - the copy's list from the close (%zu pieces) is loading: "
               "left as it is, no older outfit of ours meanwhile:%s",
               name, *reinterpret_cast<const uint32_t*>(look), *reinterpret_cast<const uint32_t*>(look + 4), n, static_cast<unsigned long long>(caller), want.size(),
               gt_diff(game, want).c_str());
        return;
    }
    if (g_gt_cur >= 0 && g_gt_cur != hit && gt_fits_raw(g_gt_outs[static_cast<size_t>(g_gt_cur)].look, token, &rec_token) == 1) {
        gt_hand(r, g_gt_outs[static_cast<size_t>(g_gt_cur)].look);
        ++g_gt_done;
        gt_say("the game dresses %s in its outfit %08x:%08x (%u pieces, asked from game+%llx) - kept in the outfit on now while ours (%zu pieces) loads:%s", name,
               *reinterpret_cast<const uint32_t*>(look), *reinterpret_cast<const uint32_t*>(look + 4), n, static_cast<unsigned long long>(caller), want.size(),
               gt_diff(game, want).c_str());
        return;
    }
    // (12-10) Not known which of ours is on (the look machines dressed them last), or it is the very one loading: the
    // game's own outfit went on here - Lucia's own head for the time ours took to load. Now another outfit of ours with
    // the same look goes on meanwhile (one the gate made and still holds; only the game's own clothes in it may be older).
    if (const int alt = gt_out_near(want, game, who, hit, token); alt >= 0) {
        GtOut& o2 = g_gt_outs[static_cast<size_t>(alt)];
        gt_hand(r, o2.look);
        o2.used = g_now;
        g_gt_cur = alt;
        ++g_gt_done;
        gt_say("the game dresses %s in its outfit %08x:%08x (%u pieces, asked from game+%llx) - given the outfit of ours with this look used last (%zu pieces) while ours (%zu pieces) loads:%s",
               name, *reinterpret_cast<const uint32_t*>(look), *reinterpret_cast<const uint32_t*>(look + 4), n, static_cast<unsigned long long>(caller), o2.want.size(),
               want.size(), gt_diff(game, want).c_str());
        return;
    }
    g_gt_cur = -1;  // the game's own goes on
    ++g_gt_left;
    gt_say("the game dresses %s in its outfit %08x:%08x (%u pieces, asked from game+%llx) - nothing of ours ready: left as it is, ours (%zu pieces) follows when its files are in",
           name, *reinterpret_cast<const uint32_t*>(look), *reinterpret_cast<const uint32_t*>(look + 4), n, static_cast<unsigned long long>(caller), want.size());
}
void gt_body_safe(GtRegs* r, const uint8_t* look, uintptr_t caller, uint64_t token)
{
    if (g_gt_inside)
        return;  // the game dresses again inside our own work: left as it is
    g_gt_inside = true;
    try {
        gt_body(r, look, caller, token);
    } catch (...) {
        g_gt_faults.fetch_add(1);
    }
    g_gt_inside = false;
}
// true when ped is a person in a used slot of the game's ped pool, found with memory reads only. A copy the game has
// let go of (the pause menu's, a shop's stand-in) is never handed to the game's own routines: on 12-09 the routine that
// gives a handle for a person read a freed copy, faulted inside a lock of the game's and left it held - the game froze.
bool gt_ped_live(uintptr_t ped)
{
    uintptr_t pp = 0;
    RawPool raw{};
    if (!ped || !rd(g_base + RVA_PED_POOL, pp) || pp < 0x10000 || !rd(pp, raw) || raw.storage < 0x10000 || raw.slots < 0x10000 || raw.stride < 0x40 ||
        raw.stride > 0x4000 || !raw.capacity || raw.capacity > 16384 || !raw.mask)
        return false;
    if (ped < raw.storage || ped >= raw.storage + static_cast<uintptr_t>(raw.capacity) * raw.stride || (ped - raw.storage) % raw.stride)
        return false;
    uint32_t st = 0;
    return rd(raw.slots + (ped - raw.storage) / raw.stride * 4, st) && (st & raw.mask) == raw.mask;
}
// One of the mod's own copies (the editor's, one it let go of, the stand-in it edits): never dressed by the gate.
bool bs_is_body_ptr(uintptr_t ped);  // bodyswap.inc
bool gt_copy_skip(uintptr_t ped)
{
    if (bs_is_body_ptr(ped))
        return true;  // the played one's other body (bodyswap.inc): its own person's look, never the gate's
    if (g_editor_peds.count(ped) || g_wself_peds.count(ped) || (g_subj.on && ped == g_subj.ptr) || ped == g_doll_leaving)
        return true;
    if (!gt_ped_live(ped))
        return true;  // not a person in the pool (any more): nothing to dress, nothing to ask the game about
    const vise::NativeHandle d = cc_doll_any();
    if (!d.valid() && g_cc_orphans.empty())
        return false;
    const vise::NativeHandle g = entity_guid(ped);
    if (!g.valid())
        return true;
    if (d.valid() && g.lo == d.lo && g.hi == d.hi)
        return true;
    for (const auto& o : g_cc_orphans)
        if (o.h.valid() && o.h.lo == g.lo && o.h.hi == g.hi)
            return true;
    return false;
}
// One request of the game's to dress a copy of the played character (a shop's stand-in, a cutscene's copy): the same rule
// as for the played one, with the copy's own outfit deciding where the set gives way (a shop's preview piece wins in
// its kind there, and only there - the played one's own outfit is not changed by a preview).
void gt_copy_body(GtRegs* r, const uint8_t* look, uintptr_t caller, uint64_t token, uintptr_t ped)
{
    const uint32_t who = g_who_played;
    if (!who || gt_who_of(ped) != who)
        return;
    const char* name = who == PERSCHAR_JASON ? "Jason" : "Lucia";
    if (!gt_ped_live(ped)) {
        static double said = -100.0;
        if (g_now - said > 30.0) {
            said = g_now;
            gt_say("a copy of %s (ped %p) is not a person in the game's ped pool - left as it is", name, reinterpret_cast<void*>(ped));
        }
        return;
    }
    if (gt_copy_skip(ped))
        return;
    Item raw[GT_MAX];
    uint32_t n = 0;
    if (!gt_read_raw(reinterpret_cast<const uint8_t*>(r->rdx), raw, &n) || n == 0) {
        ++g_gt_failed;
        gt_say("a copy of %s (ped %p): the game's outfit (asked from game+%llx) could not be read - left as it is", name, reinterpret_cast<void*>(ped),
               static_cast<unsigned long long>(caller));
        return;
    }
    std::vector<Item> game(raw, raw + n);
    if (const char* why = gt_why_not(who); *why) {
        ++g_gt_left;
        gt_say("the game dresses a copy of %s (ped %p, %u pieces, asked from game+%llx) - left as it is: %s", name, reinterpret_cast<void*>(ped), n,
               static_cast<unsigned long long>(caller), why);
        return;
    }
    if (!gt_active(who))
        return;  // the played one's own outfit is not known yet: nothing to go by
    // the set's kinds give way to the game's choices in the copy's outfit: for this one answer the copy's outfit stands
    // where the rule looks for the game's (put back right after; the gate's lock keeps the tick out meanwhile)
    std::vector<Item> want;
    {
        GtGame& gg = g_gt_game[who];
        std::vector<Item> mine = std::move(gg.pieces);
        g_gt_copy_new.clear();
        for (const auto& i : game)
            if (!contains(mine, i.h))
                g_gt_copy_new.push_back(i);
        gg.pieces = game;
        try {
            want = gt_want(who, game);
        } catch (...) {
            gg.pieces = std::move(mine);
            g_gt_copy_new.clear();
            throw;
        }
        gg.pieces = std::move(mine);
        g_gt_copy_new.clear();
    }
    GtCopy* c = gt_copy_of(ped, true);
    if (!c) {
        ++g_gt_left;
        gt_say("a copy of %s (ped %p): more than 8 copies at once - left as it is", name, reinterpret_cast<void*>(ped));
        return;
    }
    c->seen = g_now;
    if (want.empty() || want.size() > GT_MAX || wd_same(want, game)) {
        ++g_gt_left;
        c->cur = gt_out_find(want);
        gt_say("the game dresses a copy of %s (ped %p, %u pieces, asked from game+%llx) - as the mod would: left as it is", name, reinterpret_cast<void*>(ped), n,
               static_cast<unsigned long long>(caller));
        return;
    }
    // the same outfit asked for again and again within seconds: left to the game for a minute (as for the played one)
    for (auto it = g_gt_rep.begin(); it != g_gt_rep.end();)
        it = g_now - it->first > 10.0 && g_now > it->quiet_until ? g_gt_rep.erase(it) : std::next(it);
    GtRepeat* rep = nullptr;
    for (auto& x : g_gt_rep)
        if (!memcmp(x.look, look, 12))
            rep = &x;
    if (!rep && g_gt_rep.size() < 64) {
        g_gt_rep.push_back(GtRepeat{{}, 0, g_now, 0});
        memcpy(g_gt_rep.back().look, look, 12);
        rep = &g_gt_rep.back();
    }
    if (rep) {
        if (g_now < rep->quiet_until) {
            ++g_gt_left;
            return;
        }
        if (++rep->n > 8 && g_now - rep->first < 10.0) {
            rep->quiet_until = g_now + 60.0;
            ++g_gt_left;
            gt_say("the game asked for the same outfit of its own for a copy of %s %d times in %.1f s - left to it for a minute", name, rep->n, g_now - rep->first);
            return;
        }
    }
    int hit = gt_out_find(want);
    const bool fresh = hit < 0;
    std::string why;
    if (hit < 0)
        hit = gt_out_make(want, &why);  // never touches g_gt_copies: c stays good
    if (hit < 0) {
        ++g_gt_failed;
        c->cur = -1;
        gt_say("the game dresses a copy of %s (ped %p, %u pieces, asked from game+%llx): our outfit - %s - left as it is", name, reinterpret_cast<void*>(ped), n,
               static_cast<unsigned long long>(caller), why.c_str());
        return;
    }
    GtOut& o = g_gt_outs[static_cast<size_t>(hit)];
    o.used = g_now;
    uint64_t rec_token = 0;
    const int fits = gt_fits_raw(o.look, token, &rec_token);
    if (fits == 1) {  // ours is in: handed over in place of the game's
        gt_hand(r, o.look);
        c->cur = hit;
        if (c->pend == hit)
            c->pend = -1;
        ++g_gt_done;
        ++c->done;
        gt_say("the game dresses a copy of %s (ped %p) in its outfit %08x:%08x (%u pieces, asked from game+%llx) - given ours %08x:%08x instead (%zu pieces%s):%s", name,
               reinterpret_cast<void*>(ped), *reinterpret_cast<const uint32_t*>(look), *reinterpret_cast<const uint32_t*>(look + 4), n,
               static_cast<unsigned long long>(caller), *reinterpret_cast<const uint32_t*>(o.look), *reinterpret_cast<const uint32_t*>(o.look + 4), want.size(),
               fresh ? ", new" : ", kept ready", gt_diff(game, want).c_str());
        return;
    }
    if (fits == -2 || fits == 0 || fits == -3) {
        ++g_gt_failed;
        c->cur = -1;
        gt_say("the game dresses a copy of %s (ped %p): our outfit %s does not pass the dress routine's checks (%s; token %llx, its record's %llx) - left as it is", name,
               reinterpret_cast<void*>(ped), gt_hex(o.look, 12).c_str(), fits == 0 ? "no record" : fits == -2 ? "token" : "fault", static_cast<unsigned long long>(token),
               static_cast<unsigned long long>(rec_token));
        return;
    }
    // ours is still loading: on from the tick as soon as its files are in; till then the copy keeps what it shows (or, a
    // new copy, gets what the played one wears now) - never the game's own head for a moment
    c->pend = hit;
    c->pend_at = g_now;
    const int hold = c->cur >= 0 && c->cur != hit ? c->cur : g_gt_cur >= 0 && g_gt_cur != hit ? g_gt_cur : -1;
    if (hold >= 0 && gt_fits_raw(g_gt_outs[static_cast<size_t>(hold)].look, token, &rec_token) == 1) {
        const bool own = hold == c->cur;
        gt_hand(r, g_gt_outs[static_cast<size_t>(hold)].look);
        c->cur = hold;
        ++g_gt_done;
        ++c->done;
        gt_say("the game dresses a copy of %s (ped %p) in its outfit %08x:%08x (%u pieces, asked from game+%llx) - kept in %s while ours (%zu pieces) loads:%s", name,
               reinterpret_cast<void*>(ped), *reinterpret_cast<const uint32_t*>(look), *reinterpret_cast<const uint32_t*>(look + 4), n,
               static_cast<unsigned long long>(caller), own ? "the outfit on it now" : "what the played one wears", want.size(), gt_diff(game, want).c_str());
        return;
    }
    c->cur = -1;
    ++g_gt_left;
    gt_say("the game dresses a copy of %s (ped %p) in its outfit %08x:%08x (%u pieces, asked from game+%llx) - nothing of ours ready: left as it is, ours (%zu pieces) follows when its files are in",
           name, reinterpret_cast<void*>(ped), *reinterpret_cast<const uint32_t*>(look), *reinterpret_cast<const uint32_t*>(look + 4), n,
           static_cast<unsigned long long>(caller), want.size());
}
void gt_copy_body_safe(GtRegs* r, const uint8_t* look, uintptr_t caller, uint64_t token, uintptr_t ped)
{
    if (g_gt_inside)
        return;
    g_gt_inside = true;
    try {
        gt_copy_body(r, look, caller, token, ped);
    } catch (...) {
        g_gt_faults.fetch_add(1);
    }
    g_gt_inside = false;
}
// May the gate dress changed people now? "" yes, else why not.
const char* gt_person_why_not()
{
    if (!g_cfg.dress_gate)
        return "off in the ini";
    if (g_load_screen)
        return "a loading screen";
    if (g_cc.open || g_subj.on)
        return "the editor is open";
    return "";
}
// One request of the game's to dress a changed person of the world (the mod's tick not running: its lock is held).
void gt_person_body(GtRegs* r, const uint8_t* look, uintptr_t caller, uint64_t token, uintptr_t ped)
{
    if (*gt_person_why_not() || !gt_ped_live(ped) || gt_copy_skip(ped))
        return;  // (the editor: its copy of the person is never touched; the tick looks at everyone afterwards)
    uintptr_t arch = 0;
    uint64_t m = 0;
    if (!rd(ped + 0x20, arch) || arch < 0x10000 || !rd(arch + 0x60, m) || !m || model_child(m))
        return;
    const NpcEdit* e = nullptr;
    for (const auto& x : g_npc_edits)
        if (x.model == m)
            e = &x;
    if (!e || (e->look_items.empty() && e->wear.empty()))
        return;
    const vise::NativeHandle g = entity_guid(ped);  // a person in a used slot of the pool: safe to ask
    const auto it = g_pg_seen.find(ped);
    PgSeen* sn = it != g_pg_seen.end() ? &it->second : nullptr;
    if (!g.valid() || !sn || sn->lo != g.lo || sn->ok == 0 || sn->look != e->look || sn->gen != e->gen) {
        g_pg_missed.store(ped);  // not checked yet (someone new, a cutscene's new one): the tick checks them and dresses them
        ++g_gt_left;
        gt_say("the game dresses a changed person (model %016llx, ped %p, asked from game+%llx) - not checked yet: left to the mod's tick", static_cast<unsigned long long>(m),
               reinterpret_cast<void*>(ped), static_cast<unsigned long long>(caller));
        return;
    }
    if (sn->ok < 0)
        return;  // refused by the adults-only check: never dressed
    Item raw[GT_MAX];
    uint32_t n = 0;
    if (!gt_read_raw(reinterpret_cast<const uint8_t*>(r->rdx), raw, &n) || n == 0) {
        ++g_gt_failed;
        sn->defer = true;
        gt_say("a changed person (model %016llx, ped %p): the game's outfit (asked from game+%llx) could not be read - left to the mod's tick", static_cast<unsigned long long>(m),
               reinterpret_cast<void*>(ped), static_cast<unsigned long long>(caller));
        return;
    }
    std::vector<Item> game(raw, raw + n);
    int unknown = 0;
    const auto want = pg_want(*e, game, &unknown);
    if (unknown > 0) {  // pieces the tick has not read yet (clothing or not): the tick reads them and dresses them
        sn->defer = true;
        ++g_gt_left;
        gt_say("the game dresses a changed person (model %016llx, ped %p) in its outfit %08x:%08x (%u pieces) - %d of its pieces not known yet: left to the mod's tick",
               static_cast<unsigned long long>(m), reinterpret_cast<void*>(ped), *reinterpret_cast<const uint32_t*>(look), *reinterpret_cast<const uint32_t*>(look + 4), n, unknown);
        return;
    }
    if (want.empty() || want.size() > GT_MAX || wd_same(want, game)) {
        ++g_gt_left;
        return;
    }
    // the same outfit asked for again and again within seconds: left to the game for a minute (as for the played one)
    for (auto it2 = g_gt_rep.begin(); it2 != g_gt_rep.end();)
        it2 = g_now - it2->first > 10.0 && g_now > it2->quiet_until ? g_gt_rep.erase(it2) : std::next(it2);
    GtRepeat* rep = nullptr;
    for (auto& x : g_gt_rep)
        if (!memcmp(x.look, look, 12))
            rep = &x;
    if (!rep && g_gt_rep.size() < 64) {
        g_gt_rep.push_back(GtRepeat{{}, 0, g_now, 0});
        memcpy(g_gt_rep.back().look, look, 12);
        rep = &g_gt_rep.back();
    }
    if (rep) {
        if (g_now < rep->quiet_until) {
            ++g_gt_left;
            return;
        }
        if (++rep->n > 8 && g_now - rep->first < 10.0) {
            rep->quiet_until = g_now + 60.0;
            ++g_gt_left;
            gt_say("the game asked for the same outfit of its own for a changed person (model %016llx) %d times in %.1f s - left to it for a minute", static_cast<unsigned long long>(m),
                   rep->n, g_now - rep->first);
            return;
        }
    }
    GtPerson* gp = gt_person_of(ped, g.lo, m, true);
    if (!gp) {
        ++g_gt_left;
        sn->defer = true;
        return;
    }
    gp->seen = g_now;
    int hit = gt_out_find(want);
    const bool fresh = hit < 0;
    std::string why;
    if (hit < 0)
        hit = gt_out_make(want, &why);  // never touches g_gt_people: gp stays good
    if (hit < 0) {
        ++g_gt_failed;
        gp->cur = -1;
        sn->defer = true;
        gt_say("the game dresses a changed person (model %016llx, ped %p, %u pieces, asked from game+%llx): our outfit - %s - left to the mod's tick", static_cast<unsigned long long>(m),
               reinterpret_cast<void*>(ped), n, static_cast<unsigned long long>(caller), why.c_str());
        return;
    }
    GtOut& o = g_gt_outs[static_cast<size_t>(hit)];
    o.used = g_now;
    uint64_t rec_token = 0;
    const int fits = gt_fits_raw(o.look, token, &rec_token);
    if (fits == 1) {  // ours is in: handed over in place of the game's
        gt_hand(r, o.look);
        gp->cur = hit;
        if (gp->pend == hit)
            gp->pend = -1;
        ++g_gt_done;
        ++gp->done;
        sn->gate_at = g_now, sn->dofs_until = g_now + 3.0;
        gt_say("the game dresses a changed person (model %016llx, ped %p) in its outfit %08x:%08x (%u pieces, asked from game+%llx) - given the look in its clothes instead (%zu pieces%s):%s",
               static_cast<unsigned long long>(m), reinterpret_cast<void*>(ped), *reinterpret_cast<const uint32_t*>(look), *reinterpret_cast<const uint32_t*>(look + 4), n,
               static_cast<unsigned long long>(caller), want.size(), fresh ? ", new" : ", kept ready", gt_diff(game, want).c_str());
        return;
    }
    if (fits == -2 || fits == 0 || fits == -3) {
        ++g_gt_failed;
        gp->cur = -1;
        sn->defer = true;
        gt_say("a changed person (model %016llx, ped %p): our outfit %s does not pass the dress routine's checks (%s) - left to the mod's tick", static_cast<unsigned long long>(m),
               reinterpret_cast<void*>(ped), gt_hex(o.look, 12).c_str(), fits == 0 ? "no record" : fits == -2 ? "token" : "fault");
        return;
    }
    // ours is still loading: on from the tick as soon as its files are in; till then they keep what they show (ours from
    // before) when that still fits - never their own head for a moment where it can be helped
    gp->pend = hit;
    gp->pend_at = g_now;
    sn->gate_at = g_now;
    if (gp->cur >= 0 && gp->cur != hit && gt_fits_raw(g_gt_outs[static_cast<size_t>(gp->cur)].look, token, &rec_token) == 1) {
        gt_hand(r, g_gt_outs[static_cast<size_t>(gp->cur)].look);
        ++g_gt_done;
        gt_say("the game dresses a changed person (model %016llx, ped %p) in its outfit %08x:%08x - kept in ours on them now while the new one (%zu pieces) loads",
               static_cast<unsigned long long>(m), reinterpret_cast<void*>(ped), *reinterpret_cast<const uint32_t*>(look), *reinterpret_cast<const uint32_t*>(look + 4), want.size());
        return;
    }
    gp->cur = -1;
    ++g_gt_left;
    gt_say("the game dresses a changed person (model %016llx, ped %p) in its outfit %08x:%08x (%u pieces) - ours (%zu pieces) follows when its files are in",
           static_cast<unsigned long long>(m), reinterpret_cast<void*>(ped), *reinterpret_cast<const uint32_t*>(look), *reinterpret_cast<const uint32_t*>(look + 4), n, want.size());
}
void gt_person_body_safe(GtRegs* r, const uint8_t* look, uintptr_t caller, uint64_t token, uintptr_t ped)
{
    if (g_gt_inside)
        return;
    g_gt_inside = true;
    try {
        gt_person_body(r, look, caller, token, ped);
    } catch (...) {
        g_gt_faults.fetch_add(1);
    }
    g_gt_inside = false;
}
// The mod's tick (or the gate itself, for another of the game's threads) holds the lock: waited for, for 4 ms at most -
// a tick is over in well under a millisecond. Never longer: a tick that itself waits for this thread must not hang the game.
bool gt_lock_wait()
{
    LARGE_INTEGER f, t0, t;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&t0);
    for (;;) {
        if (TryAcquireSRWLockExclusive(&g_gt_mx))
            return true;
        QueryPerformanceCounter(&t);
        if ((t.QuadPart - t0.QuadPart) * 1000 >= f.QuadPart * 4)
            return false;
        SwitchToThread();
    }
}
// The game's own outfit of a re-dress of the played one the gate cannot answer (raw: no C++ objects; called from gt_cb
// on the game's thread, without the gate's lock - nothing of the mod's state is read or written but the buffer above)
void gt_miss_note(uintptr_t ped, const uint8_t* look)
{
    const uint32_t who = gt_who_of(ped);
    if (!who)
        return;
    const uint32_t seq = g_gt_seen_seq.load();  // before the read: what the gate answers while it runs is the newer one
    Item raw[GT_MAX];
    uint32_t n = 0;
    if (!gt_read_raw(look, raw, &n) || n == 0)
        return;
    AcquireSRWLockExclusive(&g_gt_miss_mx);
    memcpy(g_gt_miss_items, raw, n * sizeof(Item));
    g_gt_miss_n = n;
    g_gt_miss_who = who;
    g_gt_miss_seq = seq;
    g_gt_miss_ms = GetTickCount64();
    ReleaseSRWLockExclusive(&g_gt_miss_mx);
}
void gt_cb(GtRegs* r)
{
    volatile bool locked = false;
    __try {
        g_gt_calls.fetch_add(1, std::memory_order_relaxed);
        const uintptr_t ped = r->rcx;
        if (!ped || !g_base)
            return;
        const uintptr_t me = real_player_ptr();
        if (!me)
            return;
        bool copy = false, person = false, other = false;
        if (ped != me) {  // a copy of the played character (a shop's stand-in, a cutscene's copy): it is of the played one's model
            const uint32_t w = gt_who_of(ped);
            if (w && w == gt_who_of(me))
                copy = true;
            else if (pg_listed(ped))  // a changed person of the world (creator.inc)
                person = true;
            else if (w && g_gt_own.load() == 0)  // #17: the main character you are not playing, dressed by the game
                other = true;
            else
                return;
        }
        uint8_t look[12];
        if (r->rdx < 0x10000 || !safe_read(r->rdx, look, 12))
            return;
        if ((look[8] & 0xF) == 1)
            return;  // one piece the game adds on top (a bag, armour, a parachute): left to it
        if (other) {  // #17: only noted (no lock, nothing changed): dress_copies puts the look back on her once (plugin.cpp)
            g_gt_other_ped.store(ped);
            g_gt_other_seq.fetch_add(1);
            return;
        }
        const DWORD tid = GetCurrentThreadId();
        if (TryAcquireSRWLockExclusive(&g_gt_mx))
            locked = true;
        else if (g_gt_own.load() == 0 && g_gt_mx_owner.load() != tid && g_gt_inside_tid.load() != tid && gt_lock_wait()) {
            locked = true;  // the game's own, while the mod's tick ran on another thread: the tick was over within the wait
            ++g_gt_waited;
        } else if (!(g_gt_test && g_gt_mx_owner.load() == tid)) {  // a test put-on inside the mod's own tick: it holds the lock
            if (g_gt_own.load() > 0 && g_gt_mx_owner.load() == tid) {
                // one of the mod's own put-ons, inside its tick on this thread: which of our outfits is on now
                g_gt_own_seen.fetch_add(1);
                if (copy) {
                    if (GtCopy* c = gt_copy_of(ped, false))
                        c->cur = gt_out_of_look(look);
                } else if (person) {
                    for (auto& x : g_gt_people)
                        if (x.ptr == ped)
                            x.cur = gt_out_of_look(look);
                } else {
                    g_gt_cur = gt_out_of_look(look);
                    g_gt_own_at = g_now;
                }
            } else {
                if (g_gt_own.load() > 0 && !copy && !person)
                    g_gt_own_far.store(true);  // the mod's own, from another thread: the tick forgets which outfit is on
                if (g_gt_own.load() == 0 && !copy && !person) {
                    // the game's, on the played one, unseen: its pieces kept for the tick (read from the game's own
                    // outfit, as gt_body does), and the tick puts ours on
                    gt_miss_note(ped, reinterpret_cast<const uint8_t*>(r->rdx));
                    g_gt_me_missed.store(g_gt_tick_no.load() + 1);
                }
                if (copy && g_gt_own.load() == 0)
                    g_gt_copy_missed.store(ped);  // the game's, on a copy, unseen: the tick looks at that copy
                if (person && g_gt_own.load() == 0)
                    g_pg_missed.store(ped);  // the game's, on a changed person, unseen: the tick looks at them at once
                g_gt_busy.fetch_add(1);  // the mod's tick runs now: its state may be half changed
            }
            return;
        }
        if (g_gt_own.load() > 0 && !g_gt_test) {
            g_gt_own_seen.fetch_add(1);  // one of the mod's own put-ons, done after its tick
            if (copy) {
                if (GtCopy* c = gt_copy_of(ped, false))
                    c->cur = gt_out_of_look(look);
            } else if (person) {
                for (auto& x : g_gt_people)
                    if (x.ptr == ped)
                        x.cur = gt_out_of_look(look);
            } else {
                g_gt_cur = gt_out_of_look(look);
                g_gt_own_at = g_now;
            }
        } else {
            const uintptr_t entry_rsp = reinterpret_cast<uintptr_t>(r) + sizeof(GtRegs);
            uint64_t caller = 0, token = 0;
            rd(entry_rsp, caller);
            rd(entry_rsp + 0x28, token);
            g_gt_inside_tid.store(tid);
            if (copy)
                gt_copy_body_safe(r, look, caller >= g_base ? caller - g_base : caller, token, ped);
            else if (person)
                gt_person_body_safe(r, look, caller >= g_base ? caller - g_base : caller, token, ped);
            else
                gt_body_safe(r, look, caller >= g_base ? caller - g_base : caller, token);
            g_gt_inside_tid.store(0);
        }
        if (locked) {
            locked = false;
            ReleaseSRWLockExclusive(&g_gt_mx);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_gt_faults.fetch_add(1);
        g_gt_inside_tid.store(0);
        if (locked)
            ReleaseSRWLockExclusive(&g_gt_mx);
    }
}
// on_tick (plugin.cpp): the tick holds the gate's lock while it runs. false: this thread is inside the gate's own work
// (the game ran the tick from inside it) - the tick is skipped rather than waiting for itself.
bool gt_tick_enter()
{
    const DWORD tid = GetCurrentThreadId();
    if (g_gt_inside_tid.load() == tid)
        return false;
    AcquireSRWLockExclusive(&g_gt_mx);
    g_gt_mx_owner.store(tid);
    g_gt_tick_no.fetch_add(1);
    return true;
}
void gt_tick_leave()
{
    g_gt_mx_owner.store(0);
    ReleaseSRWLockExclusive(&g_gt_mx);
}

// ---- The mod's tick: the hook put in, outfits of ours given back, the game's outfit read where the gate saw none
// The game dressed the played one and the gate could not answer (the mod's tick held its lock for longer than the gate
// waits): what the body shows now is the game's outfit. Ours from it, as at the gate: put together (or found - the one
// kept ready) and on as soon as its files are in, mostly in this very tick. The look machines look right after, for
// whatever the gate cannot do. Not more than 6 times in 10 s: a game that dresses them again and again is left to the
// machines' own rounds.
void gt_missed_me()
{
    static double win_t0 = -100;
    static int win_n = 0;
    if (g_now - win_t0 > 10.0)
        win_t0 = g_now, win_n = 0;
    g_gt_cur = -1;
    g_gt_own_at = g_now;
    {  // the game's own outfit of that re-dress (gt_miss_note): known from now on, as if the gate had answered it
        Item raw[GT_MAX];
        uint32_t n = 0, w = 0, seq = 0;
        uint64_t ms = 0;
        AcquireSRWLockExclusive(&g_gt_miss_mx);
        n = g_gt_miss_n, w = g_gt_miss_who, seq = g_gt_miss_seq, ms = g_gt_miss_ms, g_gt_miss_n = 0;
        if (n)
            memcpy(raw, g_gt_miss_items, n * sizeof(Item));
        ReleaseSRWLockExclusive(&g_gt_miss_mx);
        // the newest the mod knows of the game's: nothing answered by the gate since, and not an old one
        const bool newest = seq == g_gt_seen_seq.load() && GetTickCount64() - ms < 1000;
        if (n && !newest)
            ++g_gt_miss_old;
        if (n && newest && w && w == g_who_played && gt_who_of(real_player_ptr()) == w) {
            std::vector<Item> game(raw, raw + n);
            const bool test = g_gt_test || (g_gt_test_last.size() == game.size() && wd_same(g_gt_test_last, game));
            gt_note_game(w, std::move(game), !test);
        }
    }
    if (++win_n > 6)
        return;
    gt_kick_looks(0.2);
    const uint32_t who = g_who_played;
    if (!gt_active(who) || *gt_why_not(who) || gt_who_of(real_player_ptr()) != who)
        return;
    const auto me = real_player_ped();
    if (!me.valid())
        return;
    const auto shown = capture(me);
    if (shown.empty())
        return;
    const auto want = gt_want(who, shown);
    if (want.empty() || want.size() > GT_MAX || wd_same(want, shown))
        return;  // as the mod would have it
    const char* name = who == PERSCHAR_JASON ? "Jason" : "Lucia";
    // (what the body shows is not noted as the game's outfit: a tick later it may be half the mod's own already - the
    // game's outfit itself was noted above, from the re-dress)
    int k = gt_out_find(want);
    std::string why;
    if (k < 0)
        k = gt_out_make(want, &why);
    if (k < 0) {
        gt_say("the game dressed %s while the mod's tick ran - our outfit: %s (left to the look machines)", name, why.c_str());
        return;
    }
    g_gt_pend = k;
    g_gt_pend_at = g_now;
    g_gt_outs[static_cast<size_t>(k)].used = g_now;
    ++g_gt_me_put;
    gt_say("the game dressed %s while the mod's tick ran - ours (%zu pieces) goes on as soon as its files are in:%s", name, want.size(), gt_diff(shown, want).c_str());
}
// The look machines ask before they dress the played one: is this very outfit the gate's own, waiting for its files (2 s at
// most)? Then it goes on from the gate's tick, and a second request for the same pieces is left out.
bool gt_handles(const std::vector<Item>& want)
{
    // The 2 s run from the first time this outfit is waited for, not from g_gt_pend_at: the gate sets that anew with
    // every re-dress of the game's, and an outfit whose files never come in would be waited for without end. Once it
    // went on, waiting for it again is a new wait (else the same outfit asked for again within 10 s was dressed twice:
    // by the gate's tick and by the look machine).
    static uint8_t look[12] = {};
    static double since = -100, seen = -100;
    static uint32_t gen = 0;
    if (!g_gt_on || g_gt_pend < 0 || g_now - g_gt_pend_at > 2.0 || *gt_why_not(g_who_played))
        return false;
    const GtOut& o = g_gt_outs[static_cast<size_t>(g_gt_pend)];
    if (o.want.size() != want.size() || !wd_same(o.want, want))
        return false;
    if (memcmp(look, o.look, 12) || g_now - seen > 10.0 || gen != g_gt_pend_gen)  // another outfit, this one after a while or after it went on: counted anew
        memcpy(look, o.look, 12), since = g_now, gen = g_gt_pend_gen;
    seen = g_now;
    return g_now - since <= 2.0;
}
void gt_tick()
{
    static bool tried = false;
    if (!tried && g_base) {
        tried = true;
        g_gt_sites = gt_sites_ok() && site_ok(S_ARCHETYPE_FROM_HASH);
        if (g_gt_sites) {
            auto arch = reinterpret_cast<uintptr_t (*)(uint64_t, uint32_t*, uint8_t)>(g_base + S_ARCHETYPE_FROM_HASH.rva);
            uint32_t id = 0;
            g_gt_arch_jason = arch(0xFBF1DAE41545B75Dull, &id, 0);
            g_gt_arch_lucia = arch(0x6B13B6B43F959856ull, &id, 0);
            if (g_lucia_model && g_lucia_model != 0x6B13B6B43F959856ull)
                g_gt_arch_lucia2 = arch(g_lucia_model, &id, 0);
            uintptr_t now = 0;
            rd(real_player_ptr() + 0x20, now);
            logf("dress gate: model records Jason %p, Lucia %p; the played one's ped has %p (%s)", reinterpret_cast<void*>(g_gt_arch_jason),
                 reinterpret_cast<void*>(g_gt_arch_lucia), reinterpret_cast<void*>(now),
                 now && now == g_gt_arch_jason ? "Jason" : now && (now == g_gt_arch_lucia || now == g_gt_arch_lucia2) ? "Lucia" : "neither - the gate leaves every outfit alone");
        }
        if (!g_cfg.dress_gate)
            logf("dress gate: off in the ini (dress_gate = 0) - the look machines put the game's changes right afterwards, as before");
        else if (!g_gt_sites)
            logf("dress gate: the game's outfit routines are not what this build expects - off (the look machines put the game's changes right afterwards)");
        else if (const std::string why = gt_hook_install(); !why.empty())
            logf("dress gate: not in place - %s", why.c_str());
        else {
            gt_hook_attach();
            g_gt_on = true;
            logf("dress gate: on - the game's own outfits for the played character get the look and the wardrobe set before they go on");
        }
    }
    if (g_gt_on && !g_cfg.dress_gate) {  // switched off in the ini: the callback goes, the stub stays (it does nothing)
        gt_hook_detach();
        g_gt_on = false;
        logf("dress gate: off (dress_gate = 0 in the ini)");
    } else if (!g_gt_on && tried && g_cfg.dress_gate && g_gt_sites && g_gt_hook && g_gt_hook->installed) {
        gt_hook_attach();
        g_gt_on = true;
        logf("dress gate: on again");
    }
    if (g_gt_inside) {  // never left set outside the gate's own work (a fault inside it): the gate works again
        g_gt_inside = false;
        logf("dress gate: its own work was cut off by a fault - it goes on with the next outfit");
    }
    if (g_gt_own_far.exchange(false))
        g_gt_cur = -1, g_gt_own_at = g_now;
    // outfits of ours not used for two minutes: given back (never the one on now or the one waiting)
    for (size_t i = 0; i < g_gt_outs.size();) {
        if (!gt_out_busy(static_cast<int>(i)) && g_now - g_gt_outs[i].used > 120.0)
            gt_out_drop(i);
        else
            ++i;
    }
    if (!g_gt_on)
        return;
    // the game dressed the played one while an earlier tick ran (in this very tick: looked at in the next - its dress
    // routine may still be at work on the other thread)
    if (uint32_t m = g_gt_me_missed.load(); m && m != g_gt_tick_no.load() + 1 && g_gt_me_missed.compare_exchange_strong(m, 0))
        gt_missed_me();
    // the outfit waiting for its files: on as soon as they are in (the mod's own put-on, as its machines do it)
    if (g_gt_pend >= 0) {
        const GtOut& o = g_gt_outs[static_cast<size_t>(g_gt_pend)];
        uint64_t tok = 0;
        const int f = gt_fits_raw(o.look, 0, &tok);
        const auto me = real_player_ped();
        const bool may = me.valid() && gt_who_of(real_player_ptr()) == g_who_played && !*gt_why_not(g_who_played);
        if (f == 1 && !may) {
            if (g_now - g_gt_pend_at > 5.0) {
                gt_say("its outfit is in, but it cannot go on now (%s) - left to the look machines", *gt_why_not(g_who_played) ? gt_why_not(g_who_played) : "another character");
                g_gt_pend = -1;
            }
        } else if (f == 1) {
            std::pair<uint64_t, uint64_t> req{};
            memcpy(&req.first, o.look, 8);
            uint32_t k = 0;
            memcpy(&k, o.look + 8, 4);
            req.second = k;
            const int pend = g_gt_pend;
            const double waited = g_now - g_gt_pend_at;
            g_gt_pend = -1;
            const bool ok = apply_request(me, req);
            if (ok)
                g_gt_cur = pend, ++g_gt_pend_gen;
            gt_say("its outfit (%zu pieces) was in after %.2f s - on %s=%d", g_gt_outs[static_cast<size_t>(pend)].want.size(), waited,
                   g_who_played == PERSCHAR_JASON ? "Jason" : "Lucia", ok);
        } else if (f != -1 || g_now - g_gt_pend_at > 5.0) {
            gt_say("its outfit did not come in (%s) - left to the look machines", f == -1 ? "5 s" : f == 0 ? "no record" : f == -2 ? "token" : "fault");
            g_gt_pend = -1;
        }
    }
    // copies of the played character: gone ones forgotten, ours put on them once its files are in, and a copy the game
    // dressed while this tick ran (the gate could not answer then) looked at again
    {
        const uint32_t who = g_who_played;
        const char* name = who == PERSCHAR_JASON ? "Jason" : "Lucia";
        const uintptr_t me_ptr = real_player_ptr();
        const uintptr_t missed = g_gt_copy_missed.exchange(0);
        if (missed && who && missed != me_ptr && gt_ped_live(missed) && gt_who_of(missed) == who && gt_active(who) && !gt_copy_skip(missed))
            gt_copy_of(missed, true);  // known from now on (looked at below)
        for (size_t i = 0; i < g_gt_copies.size();) {
            // still there? Asked with memory reads and its handle only: the pointer of a copy the game has let go of is
            // never handed to the game (see gt_ped_live)
            GtCopy& cp = g_gt_copies[i];
            bool keep = who && cp.ptr != me_ptr && gt_ped_live(cp.ptr) && gt_who_of(cp.ptr) == who;
            if (keep && cp.h.valid()) {
                if (!exists(cp.h)) {  // the game's answer for that very person: gone
                    // ... but its slot of the pool can hold the next copy of the played one already (the game let one go
                    // and made another before this tick, and the pool hands out the slot let go of last). The entry then
                    // goes on with the new one: what the gate answered for it at the dress routine (ours on it, ours
                    // waiting for its files) is its own; only the count starts over
                    const vise::NativeHandle g = entity_guid(cp.ptr);  // a person in a used slot of the pool: safe to ask, once
                    if (g.valid() && !(g.lo == cp.h.lo && g.hi == cp.h.hi) && exists(g) && !gt_copy_skip(cp.ptr)) {
                        gt_say("a copy of %s (ped %p) is gone - the game's outfit was given ours %u times on it; the next copy of %s is in its place", name,
                               reinterpret_cast<void*>(cp.ptr), cp.done, name);
                        cp.h = g;
                        cp.done = 0;
                        cp.seen = g_now;
                    } else
                        keep = false;
                }
            } else if (keep) {
                const vise::NativeHandle g = entity_guid(cp.ptr);  // a person in a used slot of the pool: safe to ask, once
                if (!g.valid() || !exists(g))
                    keep = false;
                else
                    cp.h = g;
            }
            if (!keep) {
                gt_say("a copy of %s (ped %p) is gone - the game's outfit was given ours %u times on it", name, reinterpret_cast<void*>(g_gt_copies[i].ptr),
                       g_gt_copies[i].done);
                g_gt_copies.erase(g_gt_copies.begin() + static_cast<long>(i));
                continue;
            }
            const char* why_not = gt_why_not(who);
            // dressed by the game while this tick ran: what it shows now is the game's outfit; ours from it, as at the gate
            if (g_gt_copies[i].ptr == missed && g_gt_copies[i].pend < 0 && !*why_not && gt_active(who)) {
                const auto shown = capture(g_gt_copies[i].h);
                if (!shown.empty()) {
                    std::vector<Item> want;
                    {
                        GtGame& gg = g_gt_game[who];
                        std::vector<Item> mine = std::move(gg.pieces);
                        gg.pieces = shown;
                        want = gt_want(who, shown);
                        gg.pieces = std::move(mine);
                    }
                    if (!want.empty() && want.size() <= GT_MAX && !wd_same(want, shown)) {
                        int k = gt_out_find(want);
                        std::string why;
                        if (k < 0)
                            k = gt_out_make(want, &why);  // never touches g_gt_copies
                        if (k >= 0) {
                            g_gt_copies[i].pend = k;
                            g_gt_copies[i].pend_at = g_now;
                            g_gt_outs[static_cast<size_t>(k)].used = g_now;
                            gt_say("the game dressed a copy of %s (ped %p) while the mod's tick ran - ours (%zu pieces) goes on as soon as its files are in", name,
                                   reinterpret_cast<void*>(g_gt_copies[i].ptr), want.size());
                        } else
                            gt_say("the game dressed a copy of %s (ped %p) while the mod's tick ran - our outfit: %s", name, reinterpret_cast<void*>(g_gt_copies[i].ptr),
                                   why.c_str());
                    }
                }
            }
            if (g_gt_copies[i].pend >= 0) {
                const int pend = g_gt_copies[i].pend;
                const GtOut& o = g_gt_outs[static_cast<size_t>(pend)];
                uint64_t tok = 0;
                const int f = gt_fits_raw(o.look, 0, &tok);
                const double waited = g_now - g_gt_copies[i].pend_at;
                if (f == 1 && *why_not) {
                    if (waited > 5.0) {
                        gt_say("a copy of %s (ped %p): ours is in, but cannot go on now (%s) - left as it is", name, reinterpret_cast<void*>(g_gt_copies[i].ptr), why_not);
                        g_gt_copies[i].pend = -1;
                    }
                } else if (f == 1) {
                    std::pair<uint64_t, uint64_t> req{};
                    memcpy(&req.first, o.look, 8);
                    uint32_t k = 0;
                    memcpy(&k, o.look + 8, 4);
                    req.second = k;
                    const size_t pieces = o.want.size();
                    const vise::NativeHandle h = g_gt_copies[i].h;
                    g_gt_copies[i].pend = -1;
                    const bool ok = apply_request(h, req);  // the gate sees it as the mod's own (nothing is added to the copies)
                    if (ok) {
                        g_gt_copies[i].cur = pend;
                        ++g_gt_copies[i].done;
                    }
                    gt_say("a copy of %s (ped %p): ours (%zu pieces) was in after %.2f s - on it=%d", name, reinterpret_cast<void*>(g_gt_copies[i].ptr), pieces, waited,
                           ok);
                } else if (f != -1 || waited > 5.0) {
                    gt_say("a copy of %s (ped %p): ours did not come in (%s) - left as it is", name, reinterpret_cast<void*>(g_gt_copies[i].ptr),
                           f == -1 ? "5 s" : f == 0 ? "no record" : f == -2 ? "token" : "fault");
                    g_gt_copies[i].pend = -1;
                }
            }
            ++i;
        }
    }
    // changed people of the world: gone ones forgotten, ours put on them once its files are in
    for (size_t i = 0; i < g_gt_people.size();) {
        GtPerson& gp = g_gt_people[i];
        bool keep = gt_ped_live(gp.ptr) && g_now - gp.seen < 900.0;
        vise::NativeHandle g{};
        if (keep) {
            g = entity_guid(gp.ptr);  // a person in a used slot of the pool: safe to ask
            keep = g.valid() && g.lo == gp.lo && exists(g);
        }
        if (!keep) {
            g_gt_people.erase(g_gt_people.begin() + static_cast<long>(i));
            continue;
        }
        if (gp.pend >= 0) {
            const int pend = gp.pend;
            const GtOut& o = g_gt_outs[static_cast<size_t>(pend)];
            uint64_t tok = 0;
            const int f = gt_fits_raw(o.look, 0, &tok);
            const double waited = g_now - gp.pend_at;
            const char* why_not = gt_person_why_not();
            if (f == 1 && *why_not) {
                if (waited > 5.0)
                    gp.pend = -1;
            } else if (f == 1) {
                std::pair<uint64_t, uint64_t> req{};
                memcpy(&req.first, o.look, 8);
                uint32_t k = 0;
                memcpy(&k, o.look + 8, 4);
                req.second = k;
                const size_t pieces = o.want.size();
                gp.pend = -1;
                const bool ok = apply_request(g, req);  // the gate sees it as the mod's own
                if (ok) {
                    gp.cur = pend;
                    ++gp.done;
                }
                if (const auto it = g_pg_seen.find(gp.ptr); it != g_pg_seen.end())
                    it->second.gate_at = g_now, it->second.dofs_until = g_now + 3.0;
                gt_say("a changed person (model %016llx, ped %p): the look in its clothes (%zu pieces) was in after %.2f s - on them=%d", static_cast<unsigned long long>(gp.model),
                       reinterpret_cast<void*>(gp.ptr), pieces, waited, ok);
            } else if (f != -1 || waited > 5.0) {
                gp.pend = -1;
                if (const auto it = g_pg_seen.find(gp.ptr); it != g_pg_seen.end())
                    it->second.defer = true;  // the tick dresses them
            }
        }
        ++i;
    }
    // Jason with a whole look: the person's model stays in memory, else the game refuses their pieces in our outfit
    if (g_who_played == PERSCHAR_JASON && ol_on() && g_ol.who == g_who_played)
        wd_hold_look(g_who_played);
    // people's own pieces in the played one's wardrobe set: their owners stay in memory all the while (the keeper asks
    // too, but not in a cutscene or while a look goes on - and the game refuses the piece in our outfit without them)
    if (!g_wear.empty() && g_who_played == (g_cc_who ? g_cc_who : PERSCHAR_LUCIA))
        wd_hold_set(g_wear);
    // the game's outfit read off the body: at the start, for a new character, after a load the gate saw nothing of
    // (what the game put on at the load is what the body shows before the mod touches it in this tick)
    {
        static uint32_t load_seen = 0;
        const uint32_t who = g_who_played;
        const bool fresh_load = load_seen != g_load_over_gen;
        load_seen = g_load_over_gen;
        const auto it = g_gt_game.find(who);
        const bool none = it == g_gt_game.end();
        if (who && !g_cc.open && !g_subj.on && (none || (fresh_load && it->second.at < g_load_since)) && gt_who_of(real_player_ptr()) == who) {
            const auto me = player_ped();
            if (me.valid()) {
                auto cur = capture(me);
                if (!cur.empty()) {
                    logf("dress gate: %s's outfit as the game left it read off the body (%zu pieces; %s)", who == PERSCHAR_JASON ? "Jason" : "Lucia", cur.size(),
                         none ? "a start" : "a load the gate saw nothing of");
                    gt_note_game(who, std::move(cur), false);
                }
            }
        }
    }
    // Not known which outfit of ours is on (the mod's machines dressed him last): what he should wear with the game's own
    // outfit is put together ahead once things are quiet, so the game's next re-dress is answered at once.
    if (g_gt_cur < 0 && g_gt_pend < 0 && g_now - g_gt_own_at > 1.5 && !g_cc.open && !g_subj.on) {
        static double next = 0;
        const uint32_t who = g_who_played;
        if (g_now >= next && gt_active(who) && !*gt_why_not(who) && gt_who_of(real_player_ptr()) == who) {
            next = g_now + 2.0;
            const auto w0 = gt_want(who, g_gt_game[who].pieces);
            if (!w0.empty() && w0.size() <= GT_MAX) {
                int i = gt_out_find(w0);
                std::string why;
                if (i < 0)
                    i = gt_out_make(w0, &why);
                if (i >= 0) {
                    g_gt_cur = i;
                    g_gt_outs[static_cast<size_t>(i)].used = g_now;
                    gt_say("%s's outfit (%zu pieces) is kept ready for the game's next re-dress", who == PERSCHAR_JASON ? "Jason" : "Lucia", w0.size());
                } else
                    gt_say("%s's outfit could not be kept ready: %s", who == PERSCHAR_JASON ? "Jason" : "Lucia", why.c_str());
            }
        }
    }
    static double next_say = 0;
    if (g_now >= next_say) {
        next_say = g_now + 60.0;
        static uint32_t last[5] = {};
        const uint32_t now[5] = {g_gt_done, g_gt_left, g_gt_failed, g_gt_busy.load(), g_gt_faults.load()};
        if (memcmp(now, last, sizeof now)) {
            memcpy(last, now, sizeof now);
            logf("dress gate: so far %u outfits of the game's given the look, %u left as they were, %u could not be made, %u while the mod's tick ran (%u more waited for it, %u put right from the tick, %u of their notes not the newest), %u faults; %u of the mod's own seen; %u calls in all",
                 now[0], now[1], now[2], now[3], g_gt_waited, g_gt_me_put, g_gt_miss_old, now[4], g_gt_own_seen.load(), g_gt_calls.load());
        }
    }
}
void gt_shutdown()
{
    gt_hook_detach();
    g_gt_on = false;
    if (cvl_game_thread())  // the game's lock needs one of its own threads
        for (const auto& o : g_gt_outs)
            gt_release_raw(o.state);
    else if (!g_gt_outs.empty())
        logf("dress gate: %zu outfits of ours left to the game at unload (not on one of the game's threads)", g_gt_outs.size());
    g_gt_outs.clear();
    g_gt_cur = g_gt_pend = -1;
    g_gt_copies.clear();
    g_gt_people.clear();
    g_pg_n.store(0);  // the gate's quick test finds nobody from here on
}
// panel/console: "gate" status; "gate test own" (Jason: his own look back as the game would - the gate must keep the
// look); "gate test top" (a shop's top as the game would); "gate test back" (the game's outfit from before the test)
WdPut g_gt_put;
std::vector<Item> g_gt_test_back;
std::map<int, std::vector<Item>> g_gt_test_base;  // "gate test pants": the set's baselines before the test (put back by "back")
bool g_gt_test_based = false;
int g_gt_test_want = 0;
std::string gt_cmd(const std::vector<std::string>& w)
{
    char b[512];
    if (w.size() < 2) {
        const auto it = g_gt_game.find(g_who_played);
        snprintf(b, sizeof b, "dress gate %s; %u given the look, %u left, %u failed, %u while the tick ran, %u faults, %u own, %u calls; game outfit known: %s (%zu pieces, %s); copies of the played one known: %zu; changed people dressed: %zu",
                 g_gt_on ? "on" : "off", g_gt_done, g_gt_left, g_gt_failed, g_gt_busy.load(), g_gt_faults.load(), g_gt_own_seen.load(), g_gt_calls.load(),
                 it == g_gt_game.end() ? "no" : "yes", it == g_gt_game.end() ? size_t(0) : it->second.pieces.size(),
                 it == g_gt_game.end() ? "-" : it->second.from_game ? "from the game" : "read off the body", g_gt_copies.size(), g_gt_people.size());
        return b;
    }
    if (w[1] == "test" && w.size() > 2) {
        g_gt_test_want = w[2] == "own" ? 1 : w[2] == "top" ? 2 : w[2] == "back" ? 3 : w[2] == "pants" ? 4 : w[2] == "person" ? 5 : 0;
        return g_gt_test_want ? "gate test: next tick" : "gate test own|top|pants|back|person";
    }
    return "gate | gate test own|top|back|person";
}
// The test put-ons, inside the tick but counted as the game's own (the gate works on them as on a shop's).
// "gate test person": a changed person of the world dressed by the game in their own outfit, as a cutscene does - the
// gate must give them the chosen look in those clothes (their own head and body never go on)
WdPut g_gt_put_p;
vise::NativeHandle g_gt_test_ph{};
void gt_test_tick()
{
    const auto me = real_player_ped();
    if (g_gt_put_p.st == 1) {
        g_gt_test = true;
        const int r = g_gt_put_p.poll(g_gt_test_ph);
        g_gt_test = false;
        if (r)
            logf("gate test person: put on as the game=%d", r > 0);
        return;
    }
    if (g_gt_put.st == 1) {
        g_gt_test = true;
        const int r = g_gt_put.poll(me);
        g_gt_test = false;
        if (r)
            logf("gate test: put on as the game=%d", r > 0);
        return;
    }
    if (!g_gt_test_want)
        return;
    const int t = g_gt_test_want;
    g_gt_test_want = 0;
    if (!me.valid() || g_cc.open)
        return;
    if (t == 5) {
        // the nearest changed person with a look whom the tick has checked: their own outfit as read before (their record)
        const vise::Vec3 pc = coords_of(me);
        float best = 1e9f;
        uintptr_t bp = 0;
        vise::NativeHandle bh{};
        uint64_t bm = 0;
        for (const auto& [p, sn] : g_pg_seen) {
            if (sn.ok <= 0 || !sn.look || !gt_ped_live(p))
                continue;
            const vise::NativeHandle h = entity_guid(p);
            if (!h.valid() || h.lo != sn.lo || !exists(h))
                continue;
            const vise::Vec3 c = coords_of(h);
            const float d = std::sqrt((c.x - pc.x) * (c.x - pc.x) + (c.y - pc.y) * (c.y - pc.y) + (c.z - pc.z) * (c.z - pc.z));
            uintptr_t arch = 0;
            uint64_t m = 0;
            if (d < best && rd(p + 0x20, arch) && rd(arch + 0x60, m))
                best = d, bp = p, bh = h, bm = m;
        }
        PersonRead pr;
        std::string why;
        if (!bp || !person_load(bm, pr, &why) || pr.items.size() < 3) {
            logf("gate test person: %s", !bp ? "no changed person with a look in the world" : ("their own outfit is not on record: " + why).c_str());
            return;
        }
        std::string refused;
        g_gt_test_last = pr.items;
        g_gt_test = true;
        const bool ok = g_gt_put_p.ask(pr.items, &refused);
        g_gt_test = false;
        g_gt_test_ph = bh;
        logf("gate test person: model %016llx (ped %p, %.1f m away) - their own %zu pieces asked as the game would=%d %s", static_cast<unsigned long long>(bm),
             reinterpret_cast<void*>(bp), best, pr.items.size(), ok, refused.c_str());
        return;
    }
    const auto cur = capture(me);
    std::vector<Item> v;
    const auto it = g_gt_game.find(g_who_played);
    const std::vector<Item> game = it != g_gt_game.end() ? it->second.pieces : cur;
    if (t == 1) {  // his own head and body back with the clothes the game has him in
        if (g_ol.own.empty()) {
            logf("gate test: needs Jason with a whole look on");
            return;
        }
        v = g_ol.own;
        for (const auto& i : game)
            if (ol_clothing(i.h) && !contains(v, i.h))
                v.push_back(i);
    } else if (t == 4) {  // the game's outfit with other trousers, as a shop's preview: the set's trousers must give way
        g_gt_test_back = game;
        v = game;
        auto bottom = [](uint32_t h) {
            for (int k : {10, 11, 12, 13, 14, 7, 8, 9, 29})
                if (wd_in_kind(k, h))
                    return true;
            return false;
        };
        uint32_t old = 0, pants = 0;
        for (const auto& i : v)
            if (wd_in_kind(10, i.h))
                old = i.h;
        for (uint16_t i : wd_kind_list(10))
            if (wd_usable(wd::PIECES[i]) && wd_fits(wd::PIECES[i], g_who_played == PERSCHAR_JASON ? 2 : 1) && !contains(v, wd::PIECES[i].h) && wd::PIECES[i].h != old &&
                !(g_wear.has(10) && wd_item_in(g_wear.kinds.at(10), wd::PIECES[i].h))) {
                pants = wd::PIECES[i].h;
                break;
            }
        if (!pants) {
            logf("gate test: no trousers found");
            return;
        }
        // a baseline for the set's kinds that have none yet (in memory only; "gate test back" puts the old ones back)
        if (!g_gt_test_based) {
            g_gt_test_base = g_wear.base;
            g_gt_test_based = true;
        }
        int seeded = 0;
        for (const auto& [k, x] : g_wear.kinds)
            if (!g_wear.base.count(k)) {
                std::vector<Item> b;
                for (const auto& i : game)
                    if (gt_in_related(k, i.h))
                        b.push_back(i);
                g_wear.base[k] = std::move(b);
                ++seeded;
            }
        v.erase(std::remove_if(v.begin(), v.end(), [&](const Item& i) { return bottom(i.h); }), v.end());
        v.push_back(Item{pants, WD_BASE});
        logf("gate test: the game's outfit with trousers %08x (%s) in place of %08x; the set has trousers %08x; %d baselines made for the test",
             pants, wd_find(pants) ? wd_label(*wd_find(pants)).c_str() : "?", old, g_wear.has(10) && !g_wear.kinds.at(10).empty() ? g_wear.kinds.at(10)[0].h : 0u, seeded);
    } else if (t == 2) {  // the game's outfit with another top, as a shop's preview
        g_gt_test_back = game;
        v = game;
        uint32_t old = 0, top = 0;
        for (const auto& i : v)
            if (wd_in_kind(0, i.h) || wd_in_kind(1, i.h))
                old = i.h;
        for (uint16_t i : wd_kind_list(0))
            if (wd_usable(wd::PIECES[i]) && wd_fits(wd::PIECES[i], g_who_played == PERSCHAR_JASON ? 2 : 1) && !contains(v, wd::PIECES[i].h) && wd::PIECES[i].h != old) {
                top = wd::PIECES[i].h;
                break;
            }
        if (!top) {
            logf("gate test: no top found");
            return;
        }
        v.erase(std::remove_if(v.begin(), v.end(), [](const Item& i) { return wd_in_kind(0, i.h) || wd_in_kind(1, i.h) || wd_in_kind(7, i.h); }), v.end());
        v.push_back(Item{top, WD_BASE});
        logf("gate test: the game's outfit with top %08x (%s) in place of %08x", top, wd_find(top) ? wd_label(*wd_find(top)).c_str() : "?", old);
    } else {
        if (g_gt_test_back.empty()) {
            logf("gate test: nothing to go back to");
            return;
        }
        v = g_gt_test_back;
        if (g_gt_test_based) {  // the set's baselines as they were before "gate test pants"
            g_wear.base = g_gt_test_base;
            g_gt_test_based = false;
            logf("gate test: the set's baselines put back as they were before the test");
        }
    }
    std::string why;
    g_gt_test_last = v;
    g_gt_test = true;
    const bool ok = g_gt_put.ask(v, &why);
    g_gt_test = false;
    logf("gate test %d: %zu pieces asked as the game would=%d %s", t, v.size(), ok, why.c_str());
    if (ok && coll_valid(g_gt_put.coll)) {  // the mod's own put-on: the outfit the natives give, next to the entry's first bytes
        uint8_t req[16] = {}, ent[16] = {};
        memcpy(req, &g_gt_put.req.first, 8);
        const uint32_t k = static_cast<uint32_t>(g_gt_put.req.second);
        memcpy(req + 8, &k, 4);
        const auto lookup = reinterpret_cast<GtLookup>(g_base + S_OUTFIT_LOOKUP.rva);
        const auto enter = reinterpret_cast<GtLock>(g_base + S_LOCK_ENTER.rva);
        const auto leave = reinterpret_cast<GtLock>(g_base + S_LOCK_LEAVE.rva);
        enter(g_base + RVA_OUTFIT_LOCK);
        const uintptr_t e = lookup(g_gt_put.coll);
        if (e > 0x10000)
            safe_read(e, ent, 16);
        leave(g_base + RVA_OUTFIT_LOCK);
        logf("gate test: the natives' outfit %s (record byte 39: %d); its entry starts %s", gt_hex(req, 12).c_str(), gt_rec39_raw(req), gt_hex(ent, 16).c_str());
    }
}
// test commands: "gate", "gate test own|top|back"
bool gt_cmd_op(const std::string& op)
{
    if (op != "gate" && op.rfind("gate ", 0) != 0)
        return false;
    std::vector<std::string> w;
    size_t a = 0;
    while (a < op.size()) {
        const size_t b = op.find(' ', a);
        const std::string t = op.substr(a, b == std::string::npos ? std::string::npos : b - a);
        if (!t.empty())
            w.push_back(t);
        if (b == std::string::npos)
            break;
        a = b + 1;
    }
    logf("%s", gt_cmd(w).c_str());
    return true;
}
