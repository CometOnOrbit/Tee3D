#pragma once
#include "Common.h"

namespace tee::motion {

// Signed offsets along the character's right, up, and forward axes.
struct HammerPose {
    V3 palm, axis, across;
    float size;

    V3 Head() const { return palm+axis*(1.58f*size); }
    V3 Tail() const { return palm-axis*(.59f*size); }
};

constexpr float StrikeTime = .125f;
constexpr float SwingTime = .320f;
HammerPose SampleHammer(float age, float aim, bool firstPerson);

} // namespace tee::motion
