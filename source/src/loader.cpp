// modmee.asi - the VISE plugin is only this loader. It runs modmee_core.dll (the actual
// mod) from a fresh copy and swaps in a new build whenever that file changes, so the mod can be
// updated while the game runs. VISE itself only loads plugins at game start.
//
// SPDX-License-Identifier: GPL-3.0-or-later
// The core is built on research and data from Z-ROX: credit KLVS and Z-ROX.

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <vise.hpp>

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>

namespace {

using init_fn = int (*)(const vise_host_api_v1*, const wchar_t*);
using tick_fn = void (*)(double);
using shutdown_fn = void (*)();

const vise_host_api_v1* g_api = nullptr;
vise_handle_t g_tick{};
std::filesystem::path g_dir, g_core_dir, g_core_src;
std::wstring g_base;  // the name of this .asi without the ending: every file of the mod starts with it
bool g_stand_down = false;
bool g_hot = false;  // #18: VISE loaded a copy of this .asi from plugins\.vise-hot (its plugin watch)
HMODULE g_core = nullptr;
std::filesystem::path g_core_copy;
tick_fn g_core_tick = nullptr;
shutdown_fn g_core_shutdown = nullptr;
FILETIME g_core_time{};
double g_now = 0, g_next_check = 0;
int g_failures = 0;

void logf(const char* fmt, ...)
{
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (FILE* f = _wfopen((g_dir / (g_base + L".log")).c_str(), L"ab")) {
        SYSTEMTIME st;
        GetLocalTime(&st);
        fprintf(f, "%02d:%02d:%02d.%03d [loader] %s\n", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds, buf);
        fclose(f);
    }
}

// #18 (12-11): where the mod's files are and the name they start with. With enable_plugin_watch = true VISE 0.4.0
// loads a copy of the .asi, plugins\.vise-hot\modmee.<n>.<pid>.asi: the core, the ini and the log stay in the real
// plugins folder under the real name (before, the loader looked for modmee.<n>.<pid>_core in .vise-hot - no core, and
// the log went into that hidden copy folder).
void set_paths(const std::filesystem::path& self)
{
    g_dir = self.parent_path();
    std::wstring base = self.stem().wstring();
    if (_wcsicmp(g_dir.filename().c_str(), L".vise-hot") == 0) {
        g_hot = true;
        g_dir = g_dir.parent_path();
        for (int k = 0; k < 2; ++k) {  // ".<pid>", then ".<n>"
            const size_t dot = base.rfind(L'.');
            if (dot == std::wstring::npos || dot == 0 || dot + 1 >= base.size() ||
                base.find_first_not_of(L"0123456789", dot + 1) != std::wstring::npos)
                break;
            base.resize(dot);
        }
    }
    g_base = base;
    g_core_dir = g_dir / (g_base + L"_core");
    g_core_src = g_core_dir / (g_base + L"_core.dll");
}

// #18: which VISE this is, for the log: the version from vise-bundle.json next to vise_core.dll (the runner bundle
// ships it; vise_core.dll has no version resource) and the host's ABI against the one this build was made for.
std::string vise_text(const vise_host_api_v1* host)
{
    std::string ver = "version unknown";
    std::filesystem::path core;
    if (HMODULE m = GetModuleHandleW(L"vise_core.dll")) {
        wchar_t p[MAX_PATH] = {};
        if (GetModuleFileNameW(m, p, MAX_PATH))
            core = p;
    }
    if (!core.empty()) {
        if (FILE* f = _wfopen((core.parent_path() / L"vise-bundle.json").c_str(), L"rb")) {
            char b[4096] = {};
            const size_t n = fread(b, 1, sizeof b - 1, f);
            fclose(f);
            b[n] = 0;
            if (const char* v = strstr(b, "\"version\"")) {
                v = strchr(v + 9, '"');
                const char* e = v ? strchr(v + 1, '"') : nullptr;
                if (v && e && e - v < 40)
                    ver = "version " + std::string(v + 1, e);
            }
        } else
            ver = "version unknown (no vise-bundle.json next to vise_core.dll)";
    } else
        ver = "version unknown (vise_core.dll not loaded under that name)";
    char b[512];
    snprintf(b, sizeof b, "VISE %s, host ABI %u.%u (table %u bytes) - this build needs ABI %d.%d+ (%u bytes); vise_core.dll: %ls",
             ver.c_str(), host ? host->abi_major : 0u, host ? host->abi_minor : 0u, host ? host->size : 0u, VISE_ABI_MAJOR, VISE_ABI_MINOR,
             static_cast<unsigned>(sizeof(vise_host_api_v1)), core.empty() ? L"?" : core.c_str());
    return b;
}

void unload_core()
{
    if (!g_core)
        return;
    if (g_core_shutdown)
        g_core_shutdown();
    FreeLibrary(g_core);
    g_core = nullptr;
    g_core_tick = nullptr;
    g_core_shutdown = nullptr;
    std::error_code ec;
    std::filesystem::remove(g_core_copy, ec);
}

// Loads the current core build from a copy (the build itself stays free to overwrite).
void load_core(const FILETIME& t)
{
    unload_core();
    g_core_time = t;
    wchar_t name[64];
    swprintf(name, 64, L"live_%llu.dll", static_cast<unsigned long long>(GetTickCount64()));
    g_core_copy = g_core_dir / name;
    if (!CopyFileW(g_core_src.c_str(), g_core_copy.c_str(), FALSE)) {
        logf("could not copy the core (error %lu)", GetLastError());
        return;
    }
    g_core = LoadLibraryW(g_core_copy.c_str());
    if (!g_core) {
        logf("could not load the core (error %lu)", GetLastError());
        return;
    }
    auto init = reinterpret_cast<init_fn>(GetProcAddress(g_core, "core_init"));
    g_core_tick = reinterpret_cast<tick_fn>(GetProcAddress(g_core, "core_tick"));
    g_core_shutdown = reinterpret_cast<shutdown_fn>(GetProcAddress(g_core, "core_shutdown"));
    if (!init || !g_core_tick || !g_core_shutdown) {
        logf("the core lacks its entry points");
        g_core_shutdown = nullptr;
        unload_core();
        return;
    }
    const int st = init(g_api, g_dir.c_str());
    logf("core loaded (%ls), init=%d", g_core_copy.filename().c_str(), st);
    if (st != 0)
        unload_core();
}

// Versions before 0.20.0 were called lucia_mandy.asi, with the core in lucia_mandy_core. Two loaders
// would run the mod twice, so an old one found next to this one is switched off (renamed to .off; a
// loaded file can be renamed, not deleted). If it is already running in this session it keeps the
// session and this loader stands down until the next start of the game.
const wchar_t OLD_ASI[] = L"lucia_mandy.asi";
bool old_running() { return GetModuleHandleW(OLD_ASI) != nullptr; }

void retire_old()
{
    if (g_base == L"lucia_mandy")
        return;  // this is the old one under its old name
    std::error_code ec;
    const auto old = g_dir / OLD_ASI, off = g_dir / L"lucia_mandy.asi.off";
    const bool running = old_running();
    if (std::filesystem::exists(old, ec)) {
        std::filesystem::remove(off, ec);
        const bool ok = MoveFileExW(old.c_str(), off.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
        logf("an older version (lucia_mandy.asi) is installed too: %s", ok ? "switched off (renamed to lucia_mandy.asi.off)"
                                                                            : "could not be renamed - please delete it");
    }
    if (running) {
        g_stand_down = true;
        logf("the older version is already running in this session: this one waits. Start the game once more.");
        return;
    }
    std::filesystem::remove(off, ec);
    if (std::filesystem::exists(g_dir / (g_base + L".log"), ec))
        std::filesystem::remove(g_dir / L"lucia_mandy.log", ec);  // the old loader's last lines; the log went on under the new name
    if (std::filesystem::exists(g_dir / L"lucia_mandy_core", ec)) {
        std::filesystem::remove_all(g_dir / L"lucia_mandy_core", ec);
        logf("removed the older version's folder lucia_mandy_core");
    }
}

void VISE_CALL on_tick(void*, double dt)
{
    if (g_stand_down)
        return;
    if (dt > 0 && dt < 5)
        g_now += dt;
    if (g_now >= g_next_check) {
        g_next_check = g_now + 1.0;
        if (g_base != L"lucia_mandy" && old_running()) {
            logf("the older version (lucia_mandy.asi) got loaded as well: this one stops for this session. Delete lucia_mandy.asi and start the game again.");
            unload_core();
            g_stand_down = true;
            return;
        }
        WIN32_FILE_ATTRIBUTE_DATA fa{};
        const bool have = GetFileAttributesExW(g_core_src.c_str(), GetFileExInfoStandard, &fa) != 0;
        if (have && CompareFileTime(&fa.ftLastWriteTime, &g_core_time) != 0) {
            // Wait until the file has not changed for a second (a copy may still be writing it).
            FILETIME now_ft;
            GetSystemTimeAsFileTime(&now_ft);
            ULARGE_INTEGER a{}, b{};
            a.LowPart = now_ft.dwLowDateTime;
            a.HighPart = now_ft.dwHighDateTime;
            b.LowPart = fa.ftLastWriteTime.dwLowDateTime;
            b.HighPart = fa.ftLastWriteTime.dwHighDateTime;
            if (a.QuadPart > b.QuadPart + 10000000ull)
                load_core(fa.ftLastWriteTime);
        } else if (!have && g_core) {
            logf("core file removed - unloading");
            unload_core();
            g_core_time = {};
        }
    }
    if (g_core_tick)
        g_core_tick(dt);
}

}  // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info)
{
    // #18 (12-11, "F5 does nothing", no modmee.log anywhere): the paths first, so a check that fails says which one in
    // modmee.log (before, the loader returned without a word and VISE's list simply had no Modmee)
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&on_tick), &self);
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(self, path, MAX_PATH);
    set_paths(std::filesystem::path(path));
    const vise::Host api(host);
    if (const auto st = api.check(); st != VISE_OK) {
        logf("NOT STARTED: this VISE does not fit (check failed, status %d) - %s. Update VISE to 0.4.0 or newer.", int(st), vise_text(host).c_str());
        return st;
    }
    const bool tick = api.has_capability("script_tick"), natives = api.has_natives();
    if (!tick || !natives) {
        logf("NOT STARTED: this VISE has no %s%s%s - %s. Update VISE to 0.4.0 or newer.", tick ? "" : "script_tick",
             !tick && !natives ? " and no " : "", natives ? "" : "natives", vise_text(host).c_str());
        api.log(VISE_LOG_WARN, tick ? "[modmee] not started: VISE has no natives" : "[modmee] not started: VISE has no script_tick");
        return VISE_ERR_NOT_SUPPORTED;
    }
    if (const auto st = vise::fill_info(info, "Modmee Character Editor", "0.4.0", "Modmee (built on KLVS and Z-ROX research)"); st != VISE_OK) {
        logf("NOT STARTED: VISE refused the plugin's name (status %d) - %s", int(st), vise_text(host).c_str());
        return st;
    }
    std::error_code ec;
    // the log of a version before 0.20.0 goes on under the new name
    if (g_base != L"lucia_mandy" && !std::filesystem::exists(g_dir / (g_base + L".log"), ec))
        std::filesystem::rename(g_dir / L"lucia_mandy.log", g_dir / (g_base + L".log"), ec);
    std::filesystem::create_directories(g_core_dir, ec);
    // copies left by an earlier session
    for (const auto& e : std::filesystem::directory_iterator(g_core_dir, ec))
        if (e.path().filename().wstring().rfind(L"live_", 0) == 0)
            std::filesystem::remove(e.path(), ec);
    g_api = host;
    logf("---- loader 0.4.0 started; core at %ls%s", g_core_src.c_str(), g_hot ? " (VISE runs this .asi from its plugins\\.vise-hot copy: the files stay here)" : "");
    logf("%s; this .asi: %ls", vise_text(host).c_str(), path);
    retire_old();
    if (const auto st = api.register_tick(on_tick, nullptr, &g_tick); st != VISE_OK) {
        logf("register_tick failed: %d", int(st));
        return st;
    }
    api.log(VISE_LOG_INFO, "[modmee] loader started");
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host)
{
    if (host != g_api)
        return;
    vise::Host(host).unregister_tick(g_tick);
    unload_core();
    g_api = nullptr;
}
