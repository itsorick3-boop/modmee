// tc_settle.h (0.32.0) - "has the picture stopped changing?", with no Windows code, testable alone (tools/test_settle.cpp).
// sharpness: variance of the 4-neighbour Laplacian of the luma. A square taken while the game still streams in face and hair,
//            or while the upscaler's history builds up after a camera cut, is soft; a moment later it is not.
// diff:      mean absolute luma difference of two squares (0..255).
// Settled = the square stopped moving AND stopped getting sharper (compared with `hist` frames ago, so slow sharpening counts).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace tcs {

inline float luma(const uint8_t* p) { return 0.114f * p[0] + 0.587f * p[1] + 0.299f * p[2]; }

inline float sharpness(const std::vector<uint8_t>& px, int side)
{
    if (side < 4 || px.size() < static_cast<size_t>(side) * side * 4)
        return 0.f;
    std::vector<float> g(static_cast<size_t>(side) * side);
    for (size_t i = 0; i < g.size(); ++i)
        g[i] = luma(&px[i * 4]);
    double sum = 0, sum2 = 0;
    size_t n = 0;
    for (int y = 1; y < side - 1; ++y)
        for (int x = 1; x < side - 1; ++x) {
            const size_t i = static_cast<size_t>(y) * side + x;
            const float l = -4.f * g[i] + g[i - 1] + g[i + 1] + g[i - side] + g[i + side];
            sum += l, sum2 += static_cast<double>(l) * l, ++n;
        }
    if (!n)
        return 0.f;
    const double m = sum / n;
    return static_cast<float>(std::max(0.0, sum2 / n - m * m));
}

inline float diff(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b, int side)
{
    const size_t need = static_cast<size_t>(side) * side * 4;
    if (a.size() < need || b.size() < need)
        return 255.f;
    double s = 0;
    for (size_t i = 0; i < static_cast<size_t>(side) * side; ++i)
        s += std::fabs(luma(&a[i * 4]) - luma(&b[i * 4]));
    return static_cast<float>(s / (static_cast<double>(side) * side));
}

inline bool calm(float d, float sharp_ref, float sharp_now, float calm_diff, float grow)
{
    return d <= calm_diff && sharp_now <= sharp_ref * (1.f + grow) + 0.05f;
}

struct Settler {
    int side = 0;
    float calm_diff = 2.0f, grow = 0.08f;
    int need_run = 2, hist = 3;
    uint32_t mask = 0;
    std::vector<std::vector<uint8_t>> cur, best;
    std::vector<std::vector<float>> sh;
    std::vector<float> best_sharp;
    int frames = 0, run = 0;
    bool settled = false;
    float first_sharp_sum = 0;

    void start(const std::vector<std::vector<uint8_t>>& px, uint32_t m, int s)
    {
        side = s, mask = m, frames = 0, run = 0, settled = false, first_sharp_sum = 0;
        cur = best = px;
        sh.assign(px.size(), {});
        best_sharp.assign(px.size(), 0.f);
        for (size_t i = 0; i < px.size(); ++i)
            if (mask >> i & 1u) {
                const float v = sharpness(px[i], side);
                sh[i].push_back(v), best_sharp[i] = v, first_sharp_sum += v;
            }
    }
    bool feed(const std::vector<std::vector<uint8_t>>& px, uint32_t m)
    {
        ++frames;
        bool all = true;
        for (size_t i = 0; i < cur.size(); ++i) {
            if (!(mask >> i & 1u))
                continue;
            if (i >= px.size() || !(m >> i & 1u)) {
                all = false;
                continue;
            }
            const float v = sharpness(px[i], side), d = diff(cur[i], px[i], side);
            const size_t k = sh[i].size() >= static_cast<size_t>(hist) ? sh[i].size() - hist : 0;
            const bool c = static_cast<int>(sh[i].size()) >= hist && calm(d, sh[i][k], v, calm_diff, grow);
            sh[i].push_back(v);
            cur[i] = px[i];
            if (v > best_sharp[i])
                best_sharp[i] = v, best[i] = px[i];
            all = all && c;
        }
        run = all ? run + 1 : 0;
        return settled = run >= need_run;
    }
    const std::vector<uint8_t>& result(size_t i) const { return settled ? cur[i] : best[i]; }
    float sharp_first() const
    {
        int n = 0;
        for (size_t i = 0; i < cur.size(); ++i)
            n += (mask >> i & 1u) ? 1 : 0;
        return n ? first_sharp_sum / n : 0.f;
    }
    float sharp_final() const
    {
        float s = 0;
        int n = 0;
        for (size_t i = 0; i < cur.size(); ++i)
            if (mask >> i & 1u)
                s += sharpness(result(i), side), ++n;
        return n ? s / n : 0.f;
    }
};

}  // namespace tcs
