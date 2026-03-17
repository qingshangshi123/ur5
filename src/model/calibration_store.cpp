#include "model/calibration_store.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace ur5 {

CalibrationStore::CalibrationStore(QString filePath)
    : filePath_(std::move(filePath)) {}

bool CalibrationStore::loadOffsetsDeg(std::array<double, 6>* offsetsDeg, QString* error) const {
  if (offsetsDeg == nullptr) {
    if (error != nullptr) {
      *error = "offsetsDeg pointer is null.";
    }
    return false;
  }

  QFile file(filePath_);
  if (!file.exists()) {
    *offsetsDeg = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
    return true;
  }

  if (!file.open(QIODevice::ReadOnly)) {
    if (error != nullptr) {
      *error = QString("Failed to open calibration file for reading: %1").arg(filePath_);
    }
    return false;
  }

  QJsonParseError parseError;
  const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
  if (!document.isObject()) {
    if (error != nullptr) {
      *error = QString("Invalid calibration JSON format (%1): %2")
                   .arg(parseError.errorString(), filePath_);
    }
    return false;
  }

  const QJsonArray array = document.object().value("offset_deg").toArray();
  if (array.size() != 6) {
    if (error != nullptr) {
      *error = QString("Calibration field offset_deg must contain 6 values: %1").arg(filePath_);
    }
    return false;
  }

  for (int i = 0; i < 6; ++i) {
    if (!array.at(i).isDouble()) {
      if (error != nullptr) {
        *error = QString("Calibration offset_deg[%1] must be numeric.").arg(i);
      }
      return false;
    }
    (*offsetsDeg)[i] = array.at(i).toDouble();
  }

  return true;
}

bool CalibrationStore::saveOffsetsDeg(const std::array<double, 6>& offsetsDeg, QString* error) const {
  const QFileInfo fileInfo(filePath_);
  QDir().mkpath(fileInfo.absolutePath());

  QFile file(filePath_);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    if (error != nullptr) {
      *error = QString("Failed to open calibration file for writing: %1").arg(filePath_);
    }
    return false;
  }

  QJsonArray array;
  for (const double value : offsetsDeg) {
    array.append(value);
  }

  QJsonObject root;
  root.insert("offset_deg", array);

  const QJsonDocument document(root);
  if (file.write(document.toJson(QJsonDocument::Indented)) < 0) {
    if (error != nullptr) {
      *error = QString("Failed to write calibration data: %1").arg(filePath_);
    }
    return false;
  }

  return true;
}

const QString& CalibrationStore::filePath() const {
  return filePath_;
}

}  // namespace ur5
