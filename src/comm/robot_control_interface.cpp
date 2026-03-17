#include "comm/robot_control_interface.h"

#include <QtGlobal>

namespace ur5 {

bool RobotControlInterface::sendMoveJ(const JointArray& targetJointRadians,
                                      double speed,
                                      double acceleration,
                                      QString* error) const {
  Q_UNUSED(targetJointRadians);
  Q_UNUSED(speed);
  Q_UNUSED(acceleration);

  if (error != nullptr) {
    *error = "P5 扩展占位：RTDEControlInterface 尚未集成。";
  }

  return false;
}

}  // namespace ur5
