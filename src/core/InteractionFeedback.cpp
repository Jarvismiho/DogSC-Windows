#include "InteractionFeedback.h"
#include <algorithm>
#include <cmath>
#include <random>

namespace dogsc {
namespace {
struct Profile {
    const char *key;
    double cutoff, decay, release, strength;
    int variants;
};

// Each switch has a short downstroke and a quieter release. A damped noise
// burst through a pair of one-pole filters also supplies the two motion swells.
constexpr Profile profiles[] = {
    {"typing.felt",     .13, .014, .036, .24, 5},
    {"typing.walnut",   .28, .019, .048, .34, 4},
    {"typing.laptop",   .66, .009, .027, .28, 3},
    {"typing.typewriter",.86, .021, .054, .39, 4},
    {"click.quiet",     .32, .006, .022, .18, 2},
    {"click.crisp",     .92, .006, .018, .34, 2},
    {"click.trackpad",  .17, .009, .012, .27, 2},
    {"motion.bass.push",.043, .103, .225, .45, 1},
    {"motion.bass.release",.055, .071, .117, .38, 1},
};

InteractionSoundBank::Take makeTransient(const Profile &p, unsigned seed) {
    const bool swell = p.variants == 1;
    constexpr double rate = InteractionSoundBank::sampleRate;
    const int frames = int(std::ceil((p.release + 7 * p.decay) * rate));
    std::minstd_rand random(seed);
    double body = 0, slow = 0, peak = 0;
    std::vector<double> waveform(frames);
    InteractionSoundBank::Take take;
    for (int i = 0; i < frames; ++i) {
        const double t = i / rate;
        const double noise = double(random()) / random.max() * 2 - 1;
        body += p.cutoff * (noise - body);
        slow += p.cutoff * .18 * (body - slow);
        auto impact = [](double t, double decay) {
            return t <= 0 ? 0.0 : (1 - std::exp(-t * 2400)) * std::exp(-t / decay);
        };
        const double shape = swell
            ? std::exp(-std::abs(t - p.release) / (t < p.release ? p.release * .22 : p.decay))
            : impact(t, p.decay) + .56 * impact(t - p.release, .75 * p.decay);
        const auto value = (body - slow) * shape;
        waveform[i] = value;
        if (std::abs(value) > peak) {
            take.leadFrames = i;
            peak = std::abs(value);
        }
    }
    if (swell)
        take.leadFrames = int(rate * p.release);
    const double scale = 32767 * p.strength / std::max(peak, 1e-8);
    take.stereoPcm.reserve(2 * waveform.size());
    for (double v : waveform) {
        const auto sample = int16_t(std::lround(v * scale));
        take.stereoPcm.push_back(sample);
        take.stereoPcm.push_back(sample);
    }
    return take;
}
} // namespace

QVector<InteractionSoundBank::Take> synthesizeFeedback(const QString &key) {
    QVector<InteractionSoundBank::Take> bank;
    for (const auto &p : profiles) {
        if (key != QLatin1String(p.key))
            continue;
        for (int i = 0; i < p.variants; ++i)
            bank.append(makeTransient(p, 317u + 179u * i + unsigned(p.cutoff * 1000)));
        break;
    }
    return bank;
}
} // namespace dogsc
