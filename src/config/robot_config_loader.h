#pragma once

#include <QList>
#include <QString>
#include <QVector3D>

namespace ur5 {

struct RobotLinkConfig {
  QString id;
  QString parent;
  QString meshPath;
  QVector3D jointAxis{0.0f, 0.0f, 1.0f};
  QVector3D jointOriginXyz{0.0f, 0.0f, 0.0f};
  QVector3D jointOriginRpyDeg{0.0f, 0.0f, 0.0f};
  double jointOffsetDeg{0.0};
};

struct JointBindingConfig {
  QString id;
  QString linkId;
  double sign{1.0};
  double offsetDeg{0.0};
};

struct RuntimeConfig {
  QString defaultRobotIp{"192.168.1.10"};
  int rtdeFrequencyHz{125};
  int renderFrequencyHz{60};
};

struct RobotConfig {
  QString robotName;
  QList<RobotLinkConfig> links;
  QList<JointBindingConfig> joints;
  RuntimeConfig runtime;
};

class RobotConfigLoader {
 public:
  bool loadFromFile(const QString& configFilePath, RobotConfig* outConfig, QString* error) const;
  bool validateAssets(const RobotConfig& config, const QString& projectRoot, QString* error) const;

  QString resolveAbsolutePath(const QString& projectRoot, const QString& relativePath) const;
};

QString findProjectRoot(const QString& startPath, int maxLevelsUp = 10);

}  // namespace ur5
