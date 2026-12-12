// impex_fmt.h - Modmee's shareable character file (owner 12-11: "import and export of custom NPCs / Modmee characters").
// Standard C++ only, nothing of the game: tools/impex_test.cpp builds and runs it on its own (the round trip, bad and
// foreign files). impex.inc is the game's side (the folder, the editor's rows, saved characters, people of the world).
//
//   modmee character 1          <- the first line: the format and its version (a newer one is refused, said so)
//   kind saved|person           <- a saved character of Lucia's or Jason's, or an edited person of the world
//   who lucia|jason             (saved) whose saved character it was
//   sex female|male             (shown on the card; the body rules of the editor decide when it goes on)
//   name <text>                 (shown on the card)
//   model <16 hex>              the game model: the person of the world (person), the look it sits on (saved; 0 own look)
//   ---
//   <the lines of the saved character's file or of the person's saved change, as the editor writes them>
//   pname <piece> <name>        the pieces' names (a piece this game does not have is named in the log when skipped)
//   rec ...                     (person) the record of the person whose look they wear (rec person / item / dof / sure)
#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace ix {
constexpr int VERSION = 1;
constexpr size_t MAX_BYTES = 512 * 1024;  // a character file is a few KB; anything bigger is not one
constexpr size_t MAX_LINE = 1100;         // the editor's readers take lines of up to 1200 characters
constexpr size_t MAX_LINES = 6000;

struct Head {
    int version = 0;
    std::string kind, who, sex, name;
    unsigned long long model = 0;
};
struct File {
    Head h;
    std::vector<std::string> body;          // checked lines, in order (no names, no comments)
    std::vector<std::string> rec;           // (person) the look's record, checked lines
    std::map<uint32_t, std::string> names;  // pname lines
    std::vector<std::string> skipped;       // pieces this game does not have: "Name (1a2b3c4d)" or "1a2b3c4d"
    int dropped = 0;                        // lines not read (unknown, malformed or not allowed for the kind)
    std::string why;                        // parse() false: why, in plain words
};

inline std::string trim(const std::string& s)
{
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n'))
        ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n'))
        --b;
    return s.substr(a, b - a);
}
// shown text: printable ASCII only, at most max characters
inline std::string clean_text(const std::string& s, size_t max)
{
    std::string o;
    for (unsigned char c : s)
        if (c >= 32 && c < 127 && o.size() < max)
            o += static_cast<char>(c);
    return trim(o);
}
// a file name: letters, digits, space - _ ( ) . only; no dots at the ends (nothing like "..\" can come of it)
inline std::string clean_name(const std::string& s)
{
    std::string o;
    for (unsigned char c : s) {
        if (o.size() >= 60)
            break;
        o += std::isalnum(c) || c == ' ' || c == '-' || c == '_' || c == '(' || c == ')' || c == '.' ? static_cast<char>(c) : '_';
    }
    while (!o.empty() && (o.front() == '.' || o.front() == ' '))
        o.erase(o.begin());
    while (!o.empty() && (o.back() == '.' || o.back() == ' '))
        o.pop_back();
    static const char* const dev[] = {"CON", "PRN", "AUX", "NUL", "COM1", "COM2", "COM3", "COM4", "LPT1", "LPT2", "LPT3"};
    std::string up;
    for (char c : o)
        up += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    for (const char* d : dev)
        if (up == d)
            o = "_" + o;
    return o.empty() ? std::string("character") : o;
}
// a key word (a person's model name, a slider's key): letters, digits and _ only
inline bool is_key(const std::string& s)
{
    if (s.empty() || s.size() > 64)
        return false;
    for (unsigned char c : s)
        if (!std::isalnum(c) && c != '_')
            return false;
    return true;
}
inline bool is_numbers(const std::string& s)  // hex and decimal numbers, signs, dots, colons and spaces
{
    for (unsigned char c : s)
        if (!std::isxdigit(c) && c != ' ' && c != '\t' && c != '.' && c != '-' && c != '+' && c != ':' && c != 'x' && c != 'X')
            return false;
    return true;
}
inline std::string hex64(unsigned long long m)
{
    char b[24];
    snprintf(b, sizeof b, "%016llx", m);
    return b;
}

// the whole file as text
inline std::string write(const Head& h, const std::vector<std::string>& body, const std::map<uint32_t, std::string>& names = {},
                         const std::vector<std::string>& rec = {})
{
    std::string t = "modmee character " + std::to_string(VERSION) + "\n";
    t += "kind " + h.kind + "\n";
    if (!h.who.empty())
        t += "who " + h.who + "\n";
    if (!h.sex.empty())
        t += "sex " + h.sex + "\n";
    t += "name " + clean_text(h.name, 80) + "\n";
    t += "model " + hex64(h.model) + "\n";
    t += "---\n";
    for (const std::string& l : body)
        t += trim(l) + "\n";
    for (const auto& [k, n] : names) {
        char b[16];
        snprintf(b, sizeof b, "%08x", k);
        t += std::string("pname ") + b + " " + clean_text(n, 80) + "\n";
    }
    for (const std::string& l : rec)
        t += "rec " + trim(l) + "\n";
    return t;
}

// a wardrobe line ("wear K h:v h:v ...", "wearwas", "wearbase", and the other body's "x..."): the pieces this game has,
// written back as the editor writes them; false: drop the line (malformed, or every piece of it unknown)
inline bool wear_line(const std::string& line, const std::function<bool(uint32_t)>& known, const std::map<uint32_t, std::string>& names, std::string& out,
                      std::vector<std::string>& skipped)
{
    const size_t sp = line.find(' ');
    if (sp == std::string::npos)
        return false;
    const std::string tag = line.substr(0, sp);
    const char* p = line.c_str() + sp;
    char* e = nullptr;
    const long k = strtol(p, &e, 10);
    if (e == p || k < 0 || k > 255)
        return false;
    std::string o = tag + " " + std::to_string(k);
    int had = 0, kept = 0;
    for (p = e; *p;) {
        while (*p == ' ' || *p == '\t')
            ++p;
        if (!*p)
            break;
        const unsigned long h = strtoul(p, &e, 16);
        if (e == p || h > 0xFFFFFFFFul)
            return false;
        p = e;
        unsigned long v = 0;
        bool hv = false;
        if (*p == ':') {
            v = strtoul(p + 1, &e, 16);
            if (e == p + 1 || v > 0xFFFFFFFFul)
                return false;
            p = e, hv = true;
        }
        if (*p && *p != ' ' && *p != '\t')
            return false;
        ++had;
        if (!h)
            continue;
        if (!known(static_cast<uint32_t>(h))) {
            char b[16];
            snprintf(b, sizeof b, "%08lx", h);
            const auto it = names.find(static_cast<uint32_t>(h));
            skipped.push_back(it != names.end() ? it->second + " (" + b + ")" : std::string(b));
            continue;
        }
        char b[24];
        if (hv)
            snprintf(b, sizeof b, " %08lx:%08lx", h, v);
        else
            snprintf(b, sizeof b, " %08lx", h);
        o += b;
        ++kept;
    }
    if (had > 0 && kept == 0)
        return false;  // (every piece of it unknown: the kind is left as it is, not emptied)
    out = o;
    return true;
}

// text -> File. known: a piece this game has. False: not a character file this Modmee can read (why says why).
inline bool parse(const std::string& text, File& f, const std::function<bool(uint32_t)>& known)
{
    f = File{};
    if (text.size() > MAX_BYTES)
        return f.why = "too big to be a character file", false;
    for (unsigned char c : text)
        if (c == 0)
            return f.why = "not a text file", false;
    std::vector<std::string> lines;
    for (size_t a = 0; a <= text.size();) {
        size_t b = text.find('\n', a);
        if (b == std::string::npos)
            b = text.size();
        if (b - a > MAX_LINE)
            return f.why = "a line is too long", false;
        lines.push_back(text.substr(a, b - a));
        for (char& c : lines.back())
            if (c == '\t')
                c = ' ';  // (a tab is a space to the editor's readers)
        if (lines.size() > MAX_LINES)
            return f.why = "too many lines", false;
        a = b + 1;
    }
    size_t i = 0;
    while (i < lines.size() && trim(lines[i]).empty())
        ++i;
    if (i == lines.size())
        return f.why = "empty", false;
    {
        const std::string first = trim(lines[i]);
        int v = 0;
        char tail = 0;
        if (first.rfind("\xEF\xBB\xBF", 0) == 0)  // (a BOM from an editor)
            return f.why = "saved with a byte order mark - save it as plain text (ANSI or UTF-8 without BOM)", false;
        if (sscanf(first.c_str(), "modmee character %d%c", &v, &tail) != 1)
            return f.why = "not a Modmee character file (no 'modmee character' first line)", false;
        if (v < 1)
            return f.why = "not a Modmee character file (version " + std::to_string(v) + ")", false;
        if (v > VERSION)
            return f.why = "made by a newer Modmee (format " + std::to_string(v) + "; this one reads " + std::to_string(VERSION) + ")", false;
        f.h.version = v;
    }
    for (++i; i < lines.size(); ++i) {
        const std::string l = trim(lines[i]);
        if (l == "---")
            break;
        if (l.empty() || l[0] == '#')
            continue;
        const size_t sp = l.find(' ');
        const std::string k = l.substr(0, sp), val = sp == std::string::npos ? std::string() : trim(l.substr(sp + 1));
        if (k == "kind")
            f.h.kind = val;
        else if (k == "who")
            f.h.who = val;
        else if (k == "sex")
            f.h.sex = val;
        else if (k == "name")
            f.h.name = clean_text(val, 80);
        else if (k == "model") {
            char* e = nullptr;
            const unsigned long long m = strtoull(val.c_str(), &e, 16);
            if (e == val.c_str() || *e)
                return f.why = "its model line is not a number", false;
            f.h.model = m;
        }
    }
    if (i >= lines.size())
        return f.why = "no '---' line after the header", false;
    if (f.h.kind != "saved" && f.h.kind != "person")
        return f.why = "of a kind this Modmee does not know ('" + clean_text(f.h.kind, 20) + "')", false;
    if (f.h.kind == "saved" && f.h.who != "lucia" && f.h.who != "jason")
        f.h.who = "lucia";  // (whose it was: only what the card says)
    if (f.h.kind == "person" && !f.h.model)
        return f.why = "a person without a model", false;
    if (f.h.sex != "female" && f.h.sex != "male")
        f.h.sex.clear();
    if (f.h.name.empty())
        f.h.name = f.h.kind == "person" ? "A person" : "A character";
    // the names first (a skipped piece is named whatever line the name comes in)
    for (size_t j = i + 1; j < lines.size(); ++j) {
        const std::string l = trim(lines[j]);
        unsigned h = 0;
        int at = 0;
        if (l.rfind("pname ", 0) == 0 && sscanf(l.c_str() + 6, "%x %n", &h, &at) == 1 && at > 0 && f.names.size() < 2000)
            f.names[h] = clean_text(l.substr(6 + static_cast<size_t>(at)), 80);
    }
    static const char* const SAVED[] = {"look", "headfrom", "size", "skin", "wet", "haircol", "head", "c", "face", "jiggle", "fit", "gen"};
    static const char* const PERSON[] = {"model", "label", "size", "look", "skin", "ctl"};
    const bool saved = f.h.kind == "saved";
    bool model_seen = false;
    for (size_t j = i + 1; j < lines.size(); ++j) {
        const std::string l = trim(lines[j]);
        if (l.empty() || l[0] == '#' || l.rfind("pname ", 0) == 0)
            continue;
        const size_t sp = l.find(' ');
        const std::string k = l.substr(0, sp), val = sp == std::string::npos ? std::string() : trim(l.substr(sp + 1));
        const std::string bare = !k.empty() && k[0] == 'x' && saved ? k.substr(1) : k;
        if (bare == "wear" || bare == "wearwas" || bare == "wearbase") {
            if (!saved && k[0] == 'x') {
                ++f.dropped;
                continue;
            }
            std::string o;
            if (wear_line(l, known, f.names, o, f.skipped))
                f.body.push_back(o);
            else
                ++f.dropped;
            continue;
        }
        if (!saved && k == "rec") {
            const size_t s2 = val.find(' ');
            const std::string rk = val.substr(0, s2), rv = s2 == std::string::npos ? std::string() : trim(val.substr(s2 + 1));
            if ((rk == "person" || rk == "item" || rk == "dof" || rk == "sure") && is_numbers(rv) && f.rec.size() < 600)
                f.rec.push_back(rk + " " + rv);
            else
                ++f.dropped;
            continue;
        }
        if (saved && k == "look" && val.empty()) {
            f.body.push_back("look ");  // (their own look: kept as the editor writes it - "look " - r301, the round trip lost it)
            continue;
        }
        const bool allowed = saved ? std::find(std::begin(SAVED), std::end(SAVED), k) != std::end(SAVED)
                                   : std::find(std::begin(PERSON), std::end(PERSON), k) != std::end(PERSON);
        if (!allowed || val.empty()) {
            ++f.dropped;
            continue;
        }
        bool ok;
        if (saved && (k == "look" || k == "headfrom"))
            ok = is_key(val) || (k == "look" && val == "?");
        else if (!saved && k == "label")
            ok = !clean_text(val, 60).empty();
        else if (k == "face" || k == "jiggle" || k == "fit") {
            const size_t s2 = val.find(' ');
            ok = s2 != std::string::npos && is_key(val.substr(0, s2)) && is_numbers(val.substr(s2 + 1));
        } else
            ok = is_numbers(val);
        if (ok && !saved && k == "model") {
            const unsigned long long m = strtoull(val.c_str(), nullptr, 16);
            if (m != f.h.model)
                return f.why = "its model lines do not agree", false;
            model_seen = true;
        }
        if (!ok) {
            ++f.dropped;
            continue;
        }
        f.body.push_back(!saved && k == "label" ? "label " + clean_text(val, 60) : k + " " + val);
    }
    if (!saved && !model_seen)
        f.body.insert(f.body.begin(), "model " + hex64(f.h.model));
    return true;
}
}  // namespace ix
