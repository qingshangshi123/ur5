#pragma once

#include <array>

#include <QString>

namespace ur5 {

class CalibrationStore {
 public:
  explicit CalibrationStore(QString filePath);

  bool loadOffsetsDeg(std::array<double, 6>* offsetsDeg, QString* error) const;
  bool saveOffsetsDeg(const std::array<double, 6>& offsetsDeg, QString* error) const;

  const QString& filePath() const;

 private:
  QString filePath_;
};

}  // namespace ur5
