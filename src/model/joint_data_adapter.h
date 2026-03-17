#pragma once

#include <array>

namespace ur5 {

struct JointAdapterConfig {
  std::array<double, 6> sign{{1.0, 1.0, 1.0, 1.0, 1.0, 1.0}};
  std::array<double, 6> offsetDeg{{0.0, 0.0, 0.0, 0.0, 0.0, 0.0}};
};

class JointDataAdapter {
 public:
  explicit JointDataAdapter(JointAdapterConfig config = {});

  void setConfig(const JointAdapterConfig& config);
  const JointAdapterConfig& config() const;

  std::array<double, 6> toRenderDegrees(const std::array<double, 6>& sensorRadians) const;

 private:
  JointAdapterConfig config_;
};

}  // namespace ur5
