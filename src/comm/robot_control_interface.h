#pragma once

#include <array>

#include <QString>

#include "comm/rtde_client_wrapper.h"

namespace ur5 {

class RobotControlInterface {
 public:
  bool sendMoveJ(const JointArray& targetJointRadians,
                 double speed,
                 double acceleration,
                 QString* error) const;
};

}  // namespace ur5
