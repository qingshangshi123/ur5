#include "config/robot_config_loader.h"

#include <algorithm>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

namespace {

bool parseVector3(const QJsonObject& object,
                  const char* key,
                  QVector3D* out,
                  QString* error,
                  const QVector3D& defaultValue,
                  bool required) {
  if (!object.contains(key)) {
    if (required) {
      if (error != nullptr) {
        *error = QString("Missing required field: %1").arg(key);
      }
      return false;
    }

    if (out != nullptr) {
      *out = defaultValue;
    }
    return true;
  }

  const QJsonValue value = object.value(key);
  if (!value.isArray()) {
    if (error != nullptr) {
      *error = QString("Field %1 must be an array of 3 numbers.").arg(key);
    }
    return false;
  }

  const QJsonArray array = value.toArray();
  if (array.size() != 3 || !array.at(0).isDouble() || !array.at(1).isDouble() || !array.at(2).isDouble()) {
    if (error != nullptr) {
      *error = QString("Field %1 must contain exactly 3 numeric values.").arg(key);
    }
    return false;
  }

  if (out != nullptr) {
    *out = QVector3D(static_cast<float>(array.at(0).toDouble()),
                     static_cast<float>(array.at(1).toDouble()),
                     static_cast<float>(array.at(2).toDouble()));
  }

  return true;
}

int clampInt(int value, int minValue, int maxValue) {
  return std::max(minValue, std::min(maxValue, value));
}

}  // namespace

namespace ur5 {

bool RobotConfigLoader::loadFromFile(const QString& configFilePath, RobotConfig* outConfig, QString* error) const {
  if (outConfig == nullptr) {
    if (error != nullptr) {
      *error = "outConfig pointer is null.";
    }
    return false;
  }

  QFile file(configFilePath);
  if (!file.open(QIODevice::ReadOnly)) {
    if (error != nullptr) {
      *error = QString("Failed to open robot config file: %1").arg(configFilePath);
    }
    return false;
  }

  QJsonParseError parseError;
  const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
  if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
    if (error != nullptr) {
      *error = QString("Invalid robot config JSON: %1").arg(parseError.errorString());
    }
    return false;
  }

  const QJsonObject root = document.object();
  const QJsonArray links = root.value("links").toArray();
  if (links.isEmpty()) {
    if (error != nullptr) {
      *error = "Robot config has no links.";
    }
    return false;
  }

  RobotConfig config;
  config.robotName = root.value("robot_name").toString("UR5");

  if (root.contains("runtime")) {
    const QJsonObject runtime = root.value("runtime").toObject();
    config.runtime.defaultRobotIp = runtime.value("default_robot_ip")
                                        .toString(config.runtime.defaultRobotIp)
                                        .trimmed();
    config.runtime.rtdeFrequencyHz = clampInt(runtime.value("rtde_frequency_hz")
                                                  .toInt(config.runtime.rtdeFrequencyHz),
                                              1,
                                              500);
    config.runtime.renderFrequencyHz = clampInt(runtime.value("render_frequency_hz")
                                                    .toInt(config.runtime.renderFrequencyHz),
                                                1,
                                                240);
  }

  for (int i = 0; i < links.size(); ++i) {
    if (!links.at(i).isObject()) {
      if (error != nullptr) {
        *error = QString("links[%1] must be an object.").arg(i);
      }
      return false;
    }

    const QJsonObject item = links.at(i).toObject();

    RobotLinkConfig link;
    link.id = item.value("id").toString().trimmed();
    link.parent = item.value("parent").toString().trimmed();
    link.meshPath = item.value("mesh").toString().trimmed();
    link.jointOffsetDeg = item.value("joint_offset_deg").toDouble(0.0);

    if (link.id.isEmpty() || link.meshPath.isEmpty()) {
      if (error != nullptr) {
        *error = QString("links[%1] must define non-empty id and mesh.").arg(i);
      }
      return false;
    }

    if (!parseVector3(item, "joint_axis", &link.jointAxis, error, QVector3D(0.0f, 0.0f, 1.0f), false)) {
      return false;
    }

    if (!parseVector3(item, "joint_origin_xyz", &link.jointOriginXyz, error, QVector3D(0.0f, 0.0f, 0.0f), false)) {
      return false;
    }

    if (!parseVector3(item, "joint_origin_rpy_deg", &link.jointOriginRpyDeg, error, QVector3D(0.0f, 0.0f, 0.0f), false)) {
      return false;
    }

    config.links.append(link);
  }

  const QJsonArray joints = root.value("joints").toArray();
  if (!joints.isEmpty()) {
    for (int i = 0; i < joints.size(); ++i) {
      if (!joints.at(i).isObject()) {
        if (error != nullptr) {
          *error = QString("joints[%1] must be an object.").arg(i);
        }
        return false;
      }

      const QJsonObject item = joints.at(i).toObject();
      JointBindingConfig joint;
      joint.id = item.value("id").toString().trimmed();
      joint.linkId = item.value("link").toString().trimmed();
      joint.sign = item.value("sign").toDouble(1.0);
      joint.offsetDeg = item.value("offset_deg").toDouble(0.0);

      if (joint.id.isEmpty() || joint.linkId.isEmpty()) {
        if (error != nullptr) {
          *error = QString("joints[%1] must define non-empty id and link.").arg(i);
        }
        return false;
      }

      if (joint.sign == 0.0) {
        if (error != nullptr) {
          *error = QString("joints[%1] sign cannot be zero.").arg(i);
        }
        return false;
      }

      config.joints.append(joint);
    }
  } else {
    // Backward-compatible fallback: use all non-root links as actuated joints.
    for (const RobotLinkConfig& link : config.links) {
      if (link.parent.isEmpty()) {
        continue;
      }

      JointBindingConfig joint;
      joint.id = link.id;
      joint.linkId = link.id;
      joint.sign = 1.0;
      joint.offsetDeg = 0.0;
      config.joints.append(joint);
    }
  }

  *outConfig = config;
  return true;
}

bool RobotConfigLoader::validateAssets(const RobotConfig& config, const QString& projectRoot, QString* error) const {
  if (config.links.isEmpty()) {
    if (error != nullptr) {
      *error = "Robot config links cannot be empty.";
    }
    return false;
  }

  QSet<QString> ids;
  QSet<QString> jointIds;
  int rootCount = 0;
  for (const RobotLinkConfig& link : config.links) {
    if (ids.contains(link.id)) {
      if (error != nullptr) {
        *error = QString("Duplicated link id: %1").arg(link.id);
      }
      return false;
    }
    ids.insert(link.id);

    if (link.parent.isEmpty()) {
      ++rootCount;
    }

    const QString meshAbsolutePath = resolveAbsolutePath(projectRoot, link.meshPath);
    if (!QFileInfo::exists(meshAbsolutePath)) {
      if (error != nullptr) {
        *error = QString("Mesh file not found: %1").arg(meshAbsolutePath);
      }
      return false;
    }
  }

  if (rootCount == 0) {
    if (error != nullptr) {
      *error = "At least one root link is required.";
    }
    return false;
  }

  if (config.joints.size() != 6) {
    if (error != nullptr) {
      *error = QString("Exactly 6 joint bindings are required, found %1.").arg(config.joints.size());
    }
    return false;
  }

  for (const JointBindingConfig& joint : config.joints) {
    if (jointIds.contains(joint.id)) {
      if (error != nullptr) {
        *error = QString("Duplicate joint id: %1").arg(joint.id);
      }
      return false;
    }
    jointIds.insert(joint.id);

    if (!ids.contains(joint.linkId)) {
      if (error != nullptr) {
        *error = QString("Joint %1 references unknown link: %2").arg(joint.id, joint.linkId);
      }
      return false;
    }
  }

  for (const RobotLinkConfig& link : config.links) {
    if (link.parent.isEmpty()) {
      continue;
    }

    if (!ids.contains(link.parent)) {
      if (error != nullptr) {
        *error = QString("Parent link does not exist for %1: %2").arg(link.id, link.parent);
      }
      return false;
    }

    if (link.parent == link.id) {
      if (error != nullptr) {
        *error = QString("Link cannot parent itself: %1").arg(link.id);
      }
      return false;
    }
  }

  return true;
}

QString RobotConfigLoader::resolveAbsolutePath(const QString& projectRoot, const QString& relativePath) const {
  return QDir(projectRoot).absoluteFilePath(relativePath);
}

QString findProjectRoot(const QString& startPath, int maxLevelsUp) {
  QDir cursor(startPath);
  for (int depth = 0; depth <= maxLevelsUp; ++depth) {
    const QString candidate = cursor.absolutePath();
    const bool hasCmake = QFileInfo::exists(QDir(candidate).absoluteFilePath("CMakeLists.txt"));
    const bool hasRobotConfig = QFileInfo::exists(QDir(candidate).absoluteFilePath("config/robot_ur5.json"));

    if (hasCmake && hasRobotConfig) {
      return candidate;
    }

    if (!cursor.cdUp()) {
      break;
    }
  }

  return {};
}

}  // namespace ur5


