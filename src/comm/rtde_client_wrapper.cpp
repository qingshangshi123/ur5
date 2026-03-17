#include "comm/rtde_client_wrapper.h"

#include <vector>

#include <ur_rtde/rtde_receive_interface.h>

namespace ur5 {

struct RtdeClientWrapper::Impl {
  std::unique_ptr<ur_rtde::RTDEReceiveInterface> receiver;
};

RtdeClientWrapper::RtdeClientWrapper()
    : impl_(std::make_unique<Impl>()) {}

RtdeClientWrapper::~RtdeClientWrapper() = default;

bool RtdeClientWrapper::connectToRobot(const QString& robotIp, int frequencyHz, QString* error) {
  try {
    impl_->receiver = std::make_unique<ur_rtde::RTDEReceiveInterface>(robotIp.toStdString(), frequencyHz);
    return true;
  } catch (const std::exception& ex) {
    if (error != nullptr) {
      *error = QString("RTDE connect failed: %1").arg(ex.what());
    }
    impl_->receiver.reset();
    return false;
  } catch (...) {
    if (error != nullptr) {
      *error = "RTDE connect failed with unknown exception.";
    }
    impl_->receiver.reset();
    return false;
  }
}

void RtdeClientWrapper::disconnect() {
  impl_->receiver.reset();
}

bool RtdeClientWrapper::isConnected() const {
  return impl_->receiver != nullptr;
}

bool RtdeClientWrapper::readActualQ(JointArray* jointRadians, QString* error) {
  if (jointRadians == nullptr) {
    if (error != nullptr) {
      *error = "jointRadians pointer is null.";
    }
    return false;
  }

  if (impl_->receiver == nullptr) {
    if (error != nullptr) {
      *error = "RTDE receiver is not connected.";
    }
    return false;
  }

  try {
    const std::vector<double> q = impl_->receiver->getActualQ();
    if (q.size() != 6) {
      if (error != nullptr) {
        *error = QString("Unexpected actual_q size: %1").arg(static_cast<int>(q.size()));
      }
      return false;
    }

    for (size_t i = 0; i < 6; ++i) {
      (*jointRadians)[i] = q[i];
    }

    return true;
  } catch (const std::exception& ex) {
    if (error != nullptr) {
      *error = QString("RTDE read failed: %1").arg(ex.what());
    }
    return false;
  } catch (...) {
    if (error != nullptr) {
      *error = "RTDE read failed with unknown exception.";
    }
    return false;
  }
}

}  // namespace ur5
