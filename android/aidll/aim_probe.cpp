// [CHOSEN] Isolated comparison of the production per-bot aiming calculation.
// No scene, AI scheduler, pathfinder or rendering. This is not a frame-rate test.
#include "AI/AIDLL/AI/AIBotActionPlan/BAPAAimAtPoint.h"
#include "AI/AIDLL/AI/AIBotActionPlan/BAPConTrue.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cmath>
#include <memory>
#include <vector>

int main()
{
    using namespace dice::hfe;
    using namespace dice::hfe::ai;
    std::vector<std::unique_ptr<BAPAAimAtPoint>> aims;
    for (int i = 0; i < 63; ++i)
        aims.emplace_back(new BAPAAimAtPoint(nullptr, nullptr, Vec3{}, new BAPConTrue,
                                             0, 0, nullptr, nullptr));

    using Clock = std::chrono::steady_clock;
    constexpr int steps = 1024;
    for (int bots : {15, 31, 63})
    {
        double samples[7], first = 0;
        for (int pass = -1; pass < 7; ++pass)
        {
            for (auto& aim : aims)
                for (float& pitch : aim->m_pitchErrors) pitch = 0;
            const auto begin = Clock::now();
            double sum = 0;
            for (int tick = 0; tick < steps; ++tick)
                for (int b = 0; b < bots; ++b)
                {
                    auto& aim = *aims[b];
                    aim.m_pitchErrors[tick % 10] = float((tick * 17 + b * 31) % 251 - 120) * .001f;
                    sum += static_cast<float>(aim.getAveragePitchAngle());
                }
            const auto elapsed = std::chrono::duration<double, std::nano>(Clock::now() - begin);
            if (!std::isfinite(sum) || sum == 0) return 1;
            if (pass == -1) first = sum;
            else {
                if (sum != first) return 2;
                samples[pass] = elapsed.count() / steps;
            }
        }
        std::sort(samples, samples + 7);
        std::printf("%d bots  median %.0f ns/group  sum %.6f\n", bots, samples[3], first);
    }
}
