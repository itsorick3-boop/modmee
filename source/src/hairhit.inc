// ------------------------------------------------------------------------------------------------
// hairhit.inc - hair collides with the played character's own body size (12-10, owner: "hair collison on custom
// body/clothes is not right can we fix that to").
//
// The game's hair simulation pushes hair out of capsules hung on the body bones. Their sizes are constants in the
// shared body bound (defaultmale_mr1_000_bounds / defaultfemale_fr1_000_bounds, and each garment's
// char_bipedbounds_* file): one copy for every person in the world. The mod's Height (size) makes the body bigger, but
// the capsules stay stock, so long hair sinks into the shoulders and back of a tall character.
//
// Read in the live 1.0.2.1 game (docs/HAIR-COLLISION-RESEARCH.md 6b/6c): every capsule test goes through one routine,
// game+0x4EE4640 (rdx = the capsule object, radii at +0x70/+0x74, length +0x78), called from the hair loop at
// game+0x4EE3A00. There rbx is a per-person object whose +0x48 is the person (ped). A small permanent stub at the
// routine's start calls this core: for the played character (and the editor's copy) the shared capsule is swapped for
// a copy of ours with the radii (and the bounding box) times the character's size. Nobody else changes, and the shared
// data is never written.
// The copies are made on the mod's tick from the capsules the stub has seen for the played character; a capsule that
// is not a capsule (spheres, boxes) or whose memory changed is left alone.
// ------------------------------------------------------------------------------------------------
const Site S_HAIR_CAP{0x04EE4640, {0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xec, 0x68, 0xc5, 0xf8, 0x29, 0x7c, 0x24, 0x50}};
constexpr size_t HH_PATCH_LEN = 14;  // 4 pushes, sub rsp,68h, vmovaps [rsp+50h],xmm7: whole instructions, nothing position-dependent
constexpr uint32_t HH_RET = 0x04EE3A05;  // the hair loop's call: only there is rbx the object with the person at +0x48
// the round pieces (kind 1: radius = the margin at +0x2C, the spine and pelvis pieces long hair rests on) have their own
// test, called from the same loop (same rbx)
const Site S_HAIR_SPH{0x04EE49C0, {0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xec, 0x88, 0x00, 0x00, 0x00, 0xc5, 0xf8, 0x29, 0x7c, 0x24, 0x70}};
constexpr size_t HH_PATCH_LEN2 = 17;  // 4 pushes, sub rsp,88h, vmovaps [rsp+70h],xmm7
constexpr uint32_t HH_RET2 = 0x04EE3A96;
constexpr uint64_t HH_HOOK_MAGIC = 0x314848454D444F4DULL;  // "MODMEHH1"

// what the stub keeps: the argument registers, rbx and the return address (the caller's)
struct HhRegs {
    uint64_t r9, r8, rdx, rcx, rbx, ret;
};
struct HhHook {
    uint64_t magic;
    uint64_t target;
    void* volatile cb;   // void (*)(HhRegs*), or null
    volatile LONG busy;  // threads inside the callback
    uint32_t installed;
    uint8_t saved[24];
    uint64_t tramp;
    RUNTIME_FUNCTION rf;
    uint8_t unwind[16];
    uint8_t stub[0x70];
    uint8_t tramp_code[0x40];
};
HhHook* g_hh_hook = nullptr;   // the capsule test's
HhHook* g_hh_hook2 = nullptr;  // the round pieces' test's
void hh_hook_build(HhHook* h, uintptr_t target, size_t len)
{
    memset(h, 0, sizeof *h);
    h->magic = HH_HOOK_MAGIC;
    h->target = target;
    memcpy(h->saved, reinterpret_cast<const void*>(target), len);
    uint8_t* t = h->tramp_code;
    memcpy(t, h->saved, len);
    t += len;
    st_emit(t, {0xFF, 0x25, 0, 0, 0, 0});
    const uint64_t back = target + len;
    memcpy(t, &back, 8);
    h->tramp = reinterpret_cast<uint64_t>(h->tramp_code);
    uint8_t* p = h->stub;
    st_emit(p, {0x53, 0x51, 0x52, 0x41, 0x50, 0x41, 0x51, 0x48, 0x83, 0xEC, 0x20});  // push rbx; push rcx; push rdx; push r8; push r9; sub rsp,20h
    st_emit(p, {0xF0, 0xFF, 0x05});                                                // lock inc [busy]
    st_rel(p, &h->busy);
    st_emit(p, {0x48, 0x8B, 0x05});  // mov rax,[cb]
    st_rel(p, &h->cb);
    st_emit(p, {0x48, 0x85, 0xC0, 0x74, 0x07, 0x48, 0x8D, 0x4C, 0x24, 0x20, 0xFF, 0xD0});  // test rax,rax; jz +7; lea rcx,[rsp+20h]; call rax
    st_emit(p, {0xF0, 0xFF, 0x0D});                                                      // lock dec [busy]
    st_rel(p, &h->busy);
    st_emit(p, {0x48, 0x83, 0xC4, 0x20, 0x41, 0x59, 0x41, 0x58, 0x5A, 0x59, 0x5B});  // add rsp,20h; pop r9; pop r8; pop rdx; pop rcx; pop rbx
    st_emit(p, {0xFF, 0x25});                                                        // jmp [tramp]
    st_rel(p, &h->tramp);
    // unwind data: push rbx, rcx, rdx, r8, r9, then 20h (codes newest first: offset, op)
    const uint8_t uw[16] = {0x01, 11, 6, 0x00, 11, 0x32, 7, 0x90, 5, 0x80, 3, 0x20, 2, 0x10, 1, 0x30};
    memcpy(h->unwind, uw, sizeof uw);
    const auto base = reinterpret_cast<uintptr_t>(h);
    h->rf.BeginAddress = static_cast<DWORD>(reinterpret_cast<uintptr_t>(h->stub) - base);
    h->rf.EndAddress = static_cast<DWORD>(reinterpret_cast<uintptr_t>(p) - base);
    h->rf.UnwindData = static_cast<DWORD>(reinterpret_cast<uintptr_t>(h->unwind) - base);
}
HhHook* hh_hook_find(const char* env, const Site& site)
{
    char v[40] = {};
    if (!GetEnvironmentVariableA(env, v, sizeof v))
        return nullptr;
    const auto a = static_cast<uintptr_t>(_strtoui64(v, nullptr, 16));
    HhHook probe{};
    if (a < 0x10000 || !readable(a, sizeof(HhHook)) || !safe_read(a, &probe, sizeof probe) || probe.magic != HH_HOOK_MAGIC ||
        probe.target != g_base + site.rva)
        return nullptr;
    return reinterpret_cast<HhHook*>(a);
}
std::string hh_hook_install(HhHook*& hk, const Site& site, size_t len, const char* env)
{
    if (!hk)
        hk = hh_hook_find(env, site);
    if (hk && hk->installed) {
        uint8_t now[2] = {};
        if (!safe_read(g_base + site.rva, now, 2) || now[0] != 0xFF || now[1] != 0x25)
            return "the routine's jump to the stub is gone";
        return "";
    }
    if (!site_ok(site))
        return "the routine is not what this build expects (another mod may have changed it)";
    const uintptr_t target = g_base + site.rva;
    if (!hk) {
        auto* h = static_cast<HhHook*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!h)
            return "no memory for the stub";
        hh_hook_build(h, target, len);
        FlushInstructionCache(GetCurrentProcess(), h, 0x1000);
        if (!RtlAddFunctionTable(&h->rf, 1, reinterpret_cast<DWORD64>(h)))
            logf("hair hit: could not register the stub's unwind data (continuing)");
        char v[40];
        snprintf(v, sizeof v, "%llx", static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(h)));
        SetEnvironmentVariableA(env, v);
        hk = h;
    }
    uint8_t jmp[24];
    memset(jmp, 0x90, sizeof jmp);
    jmp[0] = 0xFF;
    jmp[1] = 0x25;
    jmp[2] = jmp[3] = jmp[4] = jmp[5] = 0;
    const uint64_t to = reinterpret_cast<uint64_t>(hk->stub);
    memcpy(jmp + 6, &to, 8);
    int r = -2;
    for (int tries = 0; tries < 20 && r == -2; ++tries)
        r = st_patch_code(target, jmp, len, len);
    if (r < 0)
        return r == -1 ? "could not list the threads" : r == -2 ? "a thread stayed inside the routine's first bytes" : "could not make the code writable";
    hk->installed = 1;
    logf("hair hit: hook in place at %p (stub %p, %d threads held for the write)", reinterpret_cast<void*>(target), static_cast<void*>(hk->stub), r);
    return "";
}

// ---- the table: shared capsule -> our copy (the stub's threads read it, the tick fills it)
constexpr int HH_N = 256;
constexpr uint64_t HH_DEAD = 1;  // a slot whose capsule went away (never matches)
struct HhSlot {
    std::atomic<uint64_t> from{0};
    std::atomic<uint64_t> to{0};
    float made_for = 0;     // the size the copy was made for (tick only)
    uint8_t sig[0x20] = {};  // the shared capsule's first bytes when it was copied (tick only)
};
HhSlot g_hh_tab[HH_N];
std::atomic<uint64_t> g_hh_ped{0}, g_hh_ped2{0};
std::atomic<bool> g_hh_live{false};  // copies are used (off: the stub only notes the capsules)
std::atomic<uint32_t> g_hh_calls{0}, g_hh_mine{0}, g_hh_swaps{0}, g_hh_full{0};
bool g_hh_on = true;          // "hair hit on|off" (12-11: cleared by the owner, "hair collision was fine")
float g_hh_scale_set = 0.f;   // "hair hit scale <x>": a fixed factor for tests (0: the character's size)
uint8_t* g_hh_pool = nullptr;  // our copies, 0xA0 apart
int g_hh_pool_used = 0;
constexpr int HH_POOL_N = 400;
inline unsigned hh_hash(uint64_t a) { return static_cast<unsigned>(((a >> 4) * 0x9E3779B97F4A7C15ull) >> 56); }
void hh_cb(HhRegs* r)
{
    g_hh_calls.fetch_add(1, std::memory_order_relaxed);
    if ((r->ret != g_base + HH_RET && r->ret != g_base + HH_RET2) || r->rbx < 0x10000)
        return;
    const uint64_t me = g_hh_ped.load(std::memory_order_relaxed), me2 = g_hh_ped2.load(std::memory_order_relaxed);
    if (!me && !me2)
        return;
    const uint64_t ped = *reinterpret_cast<const uint64_t*>(r->rbx + 0x48);
    if (!ped || (ped != me && ped != me2))
        return;
    g_hh_mine.fetch_add(1, std::memory_order_relaxed);
    const uint64_t cap = r->rdx;
    if (cap < 0x10000)
        return;
    const unsigned h = hh_hash(cap);
    for (int i = 0; i < HH_N; ++i) {
        HhSlot& S = g_hh_tab[(h + i) & (HH_N - 1)];
        uint64_t f = S.from.load(std::memory_order_acquire);
        if (f == 0) {  // not seen before: note it for the tick
            if (S.from.compare_exchange_strong(f, cap, std::memory_order_acq_rel))
                return;
        }
        if (f == cap) {
            if (g_hh_live.load(std::memory_order_relaxed))
                if (const uint64_t to = S.to.load(std::memory_order_acquire)) {
                    r->rdx = to;
                    g_hh_swaps.fetch_add(1, std::memory_order_relaxed);
                }
            return;
        }
    }
    g_hh_full.fetch_add(1, std::memory_order_relaxed);
}
void hh_hook_attach()
{
    for (HhHook* h : {g_hh_hook, g_hh_hook2})
        if (h && h->installed)
            InterlockedExchangePointer(&h->cb, reinterpret_cast<void*>(&hh_cb));
}
void hh_hook_detach()
{
    if (!g_hh_hook && g_base)
        g_hh_hook = hh_hook_find("MODMEE_HAIR_HOOK", S_HAIR_CAP);
    if (!g_hh_hook2 && g_base)
        g_hh_hook2 = hh_hook_find("MODMEE_HAIR_HOOK2", S_HAIR_SPH);
    for (HhHook* h : {g_hh_hook, g_hh_hook2})
        if (h)
            InterlockedExchangePointer(&h->cb, nullptr);
    for (HhHook* h : {g_hh_hook, g_hh_hook2})
        for (int i = 0; h && i < 2000 && h->busy > 0; ++i)
            Sleep(1);
}
// the factor for the copies: the played character's size (1: nothing to do)
float hh_factor()
{
    if (g_hh_scale_set > 0)
        return g_hh_scale_set;
    const float s = cc_size_now();
    return s > 0.5f && s < 2.f ? s : 1.f;
}
// one shared capsule copied with radii and box times f; false: not a capsule we know (left alone)
bool hh_make(HhSlot& S, uint64_t cap, float f)
{
    uint8_t src[0x90];
    if (!safe_read(cap, src, sizeof src) || (src[0x10] != 2 && src[0x10] != 1))  // kind 2 = tapered capsule, 1 = round piece (boxes: later)
        return false;
    const int kind = src[0x10];
    float rp, rn;
    memcpy(&rp, src + (kind == 2 ? 0x70 : 0x2C), 4);
    memcpy(&rn, src + (kind == 2 ? 0x74 : 0x2C), 4);
    if (!(rp > 0.005f && rp < 0.5f && rn > 0.005f && rn < 0.5f))
        return false;
    uint8_t* c = reinterpret_cast<uint8_t*>(S.to.load());
    if (!c) {
        if (!g_hh_pool)
            g_hh_pool = static_cast<uint8_t*>(VirtualAlloc(nullptr, HH_POOL_N * 0xA0, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        if (!g_hh_pool || g_hh_pool_used >= HH_POOL_N)
            return false;
        c = g_hh_pool + 0xA0 * g_hh_pool_used++;
    }
    uint8_t out[0x90];
    memcpy(out, src, sizeof out);
    auto mul = [&](int off) {
        float v;
        memcpy(&v, src + off, 4);
        v *= f;
        memcpy(out + off, &v, 4);
    };
    mul(0x14);  // bounding sphere
    for (int k = 0; k < 3; ++k)
        mul(0x20 + 4 * k), mul(0x30 + 4 * k);  // box
    if (kind == 2)
        mul(0x70), mul(0x74);
    else
        mul(0x2C);  // the round piece's radius (its margin)
    memcpy(c, out, sizeof out);  // (a hair thread may read a half-new copy for one test: harmless)
    memcpy(S.sig, src, sizeof S.sig);
    S.made_for = f;
    S.to.store(reinterpret_cast<uint64_t>(c), std::memory_order_release);
    return true;
}
bool g_hh_tried = false;
double g_hh_next = 0, g_hh_said = -1e9;
int g_hh_copies = 0;
void hh_tick()
{
    if (!g_hh_tried && g_base) {
        g_hh_tried = true;
        // both routines' first bytes are checked against this game version's (site_ok) before anything is written;
        // another version (or another mod's hook there) leaves hair collision as the game has it, said in one line
        if (!site_ok(S_HAIR_CAP) && !(g_hh_hook = hh_hook_find("MODMEE_HAIR_HOOK", S_HAIR_CAP))) {
            logf("hair hit: off - the game's hair collision code is not what this version of the mod knows (another game "
                 "version, or another mod changed it); hair collides as the game has it");
            return;
        }
        if (const std::string why = hh_hook_install(g_hh_hook, S_HAIR_CAP, HH_PATCH_LEN, "MODMEE_HAIR_HOOK"); !why.empty())
            logf("hair hit: capsules not in place - %s", why.c_str());
        if (const std::string why = hh_hook_install(g_hh_hook2, S_HAIR_SPH, HH_PATCH_LEN2, "MODMEE_HAIR_HOOK2"); !why.empty())
            logf("hair hit: round pieces not in place - %s", why.c_str());
        hh_hook_attach();
        logf("hair hit: on - hair collides with the played character's own size (capsules %s, round pieces %s)",
             g_hh_hook && g_hh_hook->installed ? "yes" : "no", g_hh_hook2 && g_hh_hook2->installed ? "yes" : "no");
    }
    if (!g_hh_hook || !g_hh_hook->installed || g_now < g_hh_next)
        return;
    static double t0 = -1;  // the first seconds after a core load: the editor has not read the character's size yet (0.942 was used)
    if (t0 < 0)
        t0 = g_now;
    if (g_now - t0 < 3.0)
        return;
    g_hh_next = g_now + 0.25;
    const float f = hh_factor();
    const bool want = g_hh_on && g_cfg.hair_hit && std::fabs(f - 1.f) > 0.004f;
    g_hh_ped.store(want ? player_ptr() : 0);
    g_hh_ped2.store(want ? cc_doll_ptr() : 0);  // the editor's copy (what the editor shows), 0 when none
    if (!want) {
        g_hh_live.store(false);
        return;
    }
    int copies = 0;
    for (auto& S : g_hh_tab) {
        const uint64_t cap = S.from.load(std::memory_order_acquire);
        if (cap <= HH_DEAD)
            continue;
        uint8_t now[0x20];
        if (S.to.load() && (!safe_read(cap, now, sizeof now) || memcmp(now, S.sig, sizeof now) != 0)) {  // the shared capsule went away
            S.to.store(0);
            S.from.store(HH_DEAD);
            continue;
        }
        if (!S.to.load() || std::fabs(S.made_for - f) > 0.001f) {
            if (!hh_make(S, cap, f))
                S.from.store(HH_DEAD);  // not one of ours (the stub skips it from now on)
        }
        copies += S.to.load() != 0;
    }
    g_hh_copies = copies;
    g_hh_live.store(true);
    if (g_now - g_hh_said > 30) {
        g_hh_said = g_now;
        logf("hair hit: size %.3f - %d capsules of the played character's hair copied; capsule tests %u, the played character's %u, swapped %u, table full %u",
             f, copies, g_hh_calls.load(), g_hh_mine.load(), g_hh_swaps.load(), g_hh_full.load());
    }
}
void hh_shutdown()
{
    g_hh_live.store(false);
    g_hh_ped.store(0);
    g_hh_ped2.store(0);
    hh_hook_detach();  // no game thread may be in our callback when this DLL goes; our copies stay in memory
}
