#pragma once
#include "GameTypes.h"

namespace tee {

enum class ArenaId { Baseplate, DM1 };
const char *ArenaName(ArenaId id);

struct Terrain {
    V3 low, high;
};

struct Arena {
    ArenaId id{ArenaId::Baseplate};
    std::vector<Terrain> solids;
    V3 spawn{};
    float startYaw{};
    float halfWidth{198},halfDepth{198};

    void Load(ArenaId which,std::vector<Bot> &bots,std::vector<Pickup> &pickups);
    float SurfaceBelow(V3 feet) const;
    bool Grounded(V3 feet) const;
    void Constrain(V3 &feet,V3 &velocity) const;
    bool Cast(V3 origin,V3 direction,float &distance,V3 &normal,float margin=0) const;
};

} // namespace tee
