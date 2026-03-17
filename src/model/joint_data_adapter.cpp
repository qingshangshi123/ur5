#include "model/joint_data_adapter.h"

namespace {

constexpr double kRadToDeg = 57.29577951308232;

}

namespace ur5 {

JointDataAdapter::JointDataAdapter(JointAdapterConfig config)
    : config_(std::move(config)) {}

void JointDataAdapter::setConfig(const JointAdapterConfig& config) {
  config_ = config;
}

const JointAdapterConfig& JointDataAdapter::config() const {
  return config_;
}

std::array<double, 6> JointDataAdapter::toRenderDegrees(const std::array<double, 6>& sensorRadians) const {
  std::array<double, 6> renderDegrees{};
  for (size_t i = 0; i < renderDegrees.size(); ++i) {
    const double sensorDeg = sensorRadians[i] * kRadToDeg;
    renderDegrees[i] = config_.sign[i] * sensorDeg + config_.offsetDeg[i];
  }
  return renderDegrees;
}

}  // namespace ur5
