#pragma once

namespace tee {
enum class Proposal { Map, Kick, Spectate };

struct Vote {
    bool active{};
    Proposal type{};
    int target{};
    float remaining{};
    int yes{},no{},total{},choice{};
};
} // namespace tee
