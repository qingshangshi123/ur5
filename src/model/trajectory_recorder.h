#pragma once

#include <array>
#include <vector>

#include <QString>

namespace ur5 {

class TrajectoryRecorder {
 public:
  struct Sample {
    qint64 timestampNs{0};
    std::array<double, 6> jointDeg{};
  };

  void start();
  void stop();
  bool isRecording() const;

  void clear();
  void addSample(qint64 timestampNs, const std::array<double, 6>& jointDeg);

  int sampleCount() const;
  bool saveCsv(const QString& csvPath, QString* error) const;

 private:
  bool recording_{false};
  std::vector<Sample> samples_;
};

}  // namespace ur5
