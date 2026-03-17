#include "comm/robot_monitor_thread.h"

#include <algorithm>
#include <chrono>

#include <QMetaType>
#include <QMutexLocker>

namespace ur5 {

RobotMonitorThread::RobotMonitorThread(QObject* parent)
    : QThread(parent) {
  qRegisterMetaType<ur5::JointArray>("ur5::JointArray");
}

RobotMonitorThread::~RobotMonitorThread() {
  stop();
}

void RobotMonitorThread::start(const QString& robotIp, int frequencyHz) {
  stop();

  {
    QMutexLocker locker(&mutex_);
    robotIp_ = robotIp.trimmed();
    frequencyHz_ = std::max(1, std::min(500, frequencyHz));
    sequence_ = 0;
    stopRequested_.store(false);
  }

  QThread::start();
}

void RobotMonitorThread::stop() {
  stopRequested_.store(true);
  if (isRunning()) {
    wait();
  }
}

void RobotMonitorThread::run() {
  QString robotIp;
  int frequencyHz = 125;
  int reconnectIntervalMs = 1000;

  {
    QMutexLocker locker(&mutex_);
    robotIp = robotIp_;
    frequencyHz = frequencyHz_;
    reconnectIntervalMs = reconnectIntervalMs_;
  }

  if (robotIp.isEmpty()) {
    emit connectionStateChanged(false, "机器人 IP 为空。");
    return;
  }

  while (!stopRequested_.load()) {
    QString error;
    if (!rtdeClient_.connectToRobot(robotIp, frequencyHz, &error)) {
      emit connectionStateChanged(false,
                                  QString("连接失败（%1），%2 ms 后重试")
                                      .arg(error)
                                      .arg(reconnectIntervalMs));
      msleep(static_cast<unsigned long>(reconnectIntervalMs));
      continue;
    }

    emit connectionStateChanged(true,
                                QString("已连接 %1，频率 %2 Hz")
                                    .arg(robotIp)
                                    .arg(frequencyHz));

    while (!stopRequested_.load()) {
      JointArray q{};
      if (!rtdeClient_.readActualQ(&q, &error)) {
        emit connectionStateChanged(false, QString("读取失败：%1").arg(error));
        break;
      }

      const qint64 timestampNs = static_cast<qint64>(
          std::chrono::duration_cast<std::chrono::nanoseconds>(
              std::chrono::steady_clock::now().time_since_epoch())
              .count());

      emit jointStateReceived(q, timestampNs, ++sequence_);
    }

    rtdeClient_.disconnect();

    if (!stopRequested_.load()) {
      msleep(static_cast<unsigned long>(reconnectIntervalMs));
    }
  }

  rtdeClient_.disconnect();
  emit connectionStateChanged(false, "监控线程已停止。");
}

}  // namespace ur5
