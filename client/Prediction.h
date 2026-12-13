#pragma once
#include "Simulation.h"
#include <deque>

namespace tee {
struct MoveSample {
    uint32_t sequence;
    int buttons;
    float yaw,pitch,distance;
    bool first;
};

// Commands in flight are replayed once per new authoritative state. Between
// snapshots input advances at render rate, not at the server's 50 Hz.
struct Prediction {
    static constexpr size_t MaxSamples=12;
    std::deque<MoveSample> pending;
    void Sent(MoveSample sample);
    void Reconcile(Simulation &game,uint32_t ack,V3 previous,float previousStride,bool reset);
};
} // namespace tee
