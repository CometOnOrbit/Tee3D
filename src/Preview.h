#pragma once
#include <optional>

namespace tee {
std::optional<int> RunPreviewIfRequested(HINSTANCE instance);
}
