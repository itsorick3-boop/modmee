// g++ -std=c++17 -O2 -I../source/src test_settle.cpp -o t && ./t
// Synthetic check of tc_settle.h: a textured 192x192 picture that sharpens over 10 frames, then holds still.
#include "tc_settle.h"
#include <cstdio>
#include <random>
static std::vector<uint8_t> blur1(const std::vector<uint8_t>& a, int s)
{
    std::vector<uint8_t> o = a;
    for (int y = 1; y < s - 1; ++y)
        for (int x = 1; x < s - 1; ++x)
            for (int c = 0; c < 3; ++c) {
                int t = 0;
                for (int dy = -1; dy <= 1; ++dy)
                    for (int dx = -1; dx <= 1; ++dx) t += a[(static_cast<size_t>(y + dy) * s + x + dx) * 4 + c];
                o[(static_cast<size_t>(y) * s + x) * 4 + c] = static_cast<uint8_t>(t / 9);
            }
    return o;
}
int main()
{
    const int S = 192;
    std::mt19937 rng(3);
    std::vector<uint8_t> cl(S * S * 4, 255);
    for (int y = 0; y < S; ++y)
        for (int x = 0; x < S; ++x) {
            const int v = ((x / 6 + y / 6) & 1) ? 200 : 60;
            for (int c = 0; c < 3; ++c) cl[(static_cast<size_t>(y) * S + x) * 4 + c] = static_cast<uint8_t>(v + rng() % 10);
        }
    std::vector<std::vector<uint8_t>> seq;
    for (int k = 10; k >= 0; --k) { auto f = cl; for (int i = 0; i < k; ++i) f = blur1(f, S); seq.push_back(f); }
    for (int j = 0; j < 8; ++j) { auto f = cl; for (auto& b : f) { int v = b + static_cast<int>(rng() % 3) - 1; b = static_cast<uint8_t>(std::clamp(v, 0, 255)); } seq.push_back(f); }
    int fails = 0;
    tcs::Settler st; st.start({seq[0]}, 1u, S);
    int acc = -1;
    for (size_t i = 1; i < seq.size() && acc < 0; ++i) if (st.feed({seq[i]}, 1u)) acc = static_cast<int>(i);
    printf("settled at frame %d, sharpness %.0f -> %.0f (clear %.0f)\n", acc, st.sharp_first(), st.sharp_final(), tcs::sharpness(cl, S));
    if (acc < 11 || st.sharp_final() < 0.9f * tcs::sharpness(cl, S)) { puts("FAIL: accepted while still soft"); ++fails; }
    tcs::Settler t2; t2.start({seq[3]}, 1u, S);
    for (size_t i = 4; i <= 10; ++i) t2.feed({seq[i]}, 1u);
    if (t2.settled || t2.sharp_final() < tcs::sharpness(seq[10], S) - 0.01f) { puts("FAIL: never-settled case must keep the sharpest frame"); ++fails; }
    puts(fails ? "FAILED" : "all tests passed");
    return fails;
}
