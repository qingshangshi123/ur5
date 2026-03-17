#include "model/trajectory_recorder.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>

namespace ur5 {

void TrajectoryRecorder::start() {
  recording_ = true;
}

void TrajectoryRecorder::stop() {
  recording_ = false;
}

bool TrajectoryRecorder::isRecording() const {
  return recording_;
}

void TrajectoryRecorder::clear() {
  samples_.clear();
}

void TrajectoryRecorder::addSample(qint64 timestampNs, const std::array<double, 6>& jointDeg) {
  if (!recording_) {
    return;
  }

  samples_.push_back(Sample{timestampNs, jointDeg});
}

int TrajectoryRecorder::sampleCount() const {
  return static_cast<int>(samples_.size());
}

bool TrajectoryRecorder::saveCsv(const QString& csvPath, QString* error) const {
  const QFileInfo outputInfo(csvPath);
  QDir().mkpath(outputInfo.absolutePath());

  QFile file(csvPath);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
    if (error != nullptr) {
      *error = QString("无法打开轨迹 CSV 文件进行写入：%1").arg(csvPath);
    }
    return false;
  }

  QTextStream stream(&file);
  stream << "timestamp_ns,j1_deg,j2_deg,j3_deg,j4_deg,j5_deg,j6_deg\n";

  for (const Sample& sample : samples_) {
    stream << sample.timestampNs;
    for (const double value : sample.jointDeg) {
      stream << ',' << value;
    }
    stream << '\n';
  }

  return true;
}

}  // namespace ur5
