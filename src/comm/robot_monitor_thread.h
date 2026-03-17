#pragma once

#include <atomic>
#include <array>

#include <QMutex>
#include <QThread>

#include "comm/rtde_client_wrapper.h"

namespace ur5 {

class RobotMonitorThread : public QThread {
  Q_OBJECT

 public:
  explicit RobotMonitorThread(QObject* parent = nullptr);
  ~RobotMonitorThread() override;

  void start(const QString& robotIp, int frequencyHz = 125);
  void stop();

 signals:
  void connectionStateChanged(bool connected, const QString& message);
  void jointStateReceived(ur5::JointArray jointRadians, qint64 timestampNs, quint64 sequence);

 protected:
  void run() override;

 private:
  mutable QMutex mutex_;
  QString robotIp_;
  int frequencyHz_{125};
  int reconnectIntervalMs_{1000};

  std::atomic_bool stopRequested_{false};
  RtdeClientWrapper rtdeClient_;
  quint64 sequence_{0};
};

}  // namespace ur5

Q_DECLARE_METATYPE(ur5::JointArray)
