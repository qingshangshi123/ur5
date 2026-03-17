#pragma once

#include <QHash>
#include <QObject>
#include <QStringList>
#include <QVector3D>

#include "config/robot_config_loader.h"

namespace Qt3DCore {
class QEntity;
class QTransform;
}

namespace ur5 {

class RobotSceneController : public QObject {
 public:
  explicit RobotSceneController(QObject* parent = nullptr);

  bool buildScene(Qt3DCore::QEntity* sceneRoot,
                  const RobotConfig& config,
                  const QString& projectRoot,
                  QString* error);

  void setJointAngleDeg(const QString& linkId, float angleDeg);
  QStringList linkIds() const;

 private:
  struct LinkRuntime {
    Qt3DCore::QEntity* originEntity{nullptr};
    Qt3DCore::QEntity* jointEntity{nullptr};
    Qt3DCore::QTransform* jointTransform{nullptr};
    QVector3D axis{0.0f, 0.0f, 1.0f};
    float offsetDeg{0.0f};
  };

  QHash<QString, LinkRuntime> runtimeById_;
};

}  // namespace ur5
