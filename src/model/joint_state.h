#pragma once

#include <array>
#include <cstdint>

namespace ur5 {

struct JointState {
  std::array<double, 6> radians{};
  std::int64_t timestampNs{0};
  std::uint64_t sequence{0};
};

}  // namespace ur5
