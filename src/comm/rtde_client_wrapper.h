#pragma once

#include <array>
#include <memory>

#include <QString>

namespace ur5 {

using JointArray = std::array<double, 6>;

class RtdeClientWrapper {
 public:
  RtdeClientWrapper();
  ~RtdeClientWrapper();

  bool connectToRobot(const QString& robotIp, int frequencyHz, QString* error);
  void disconnect();

  bool isConnected() const;
  bool readActualQ(JointArray* jointRadians, QString* error);

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

}  // namespace ur5
