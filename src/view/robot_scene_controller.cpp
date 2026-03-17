#include "view/robot_scene_controller.h"

#include <QDir>
#include <QHash>
#include <QList>
#include <QQuaternion>
#include <QSet>

#include <Qt3DCore/QEntity>
#include <Qt3DCore/QTransform>

#include "view/robot_entity_factory.h"

namespace ur5 {

RobotSceneController::RobotSceneController(QObject* parent)
    : QObject(parent) {}

bool RobotSceneController::buildScene(Qt3DCore::QEntity* sceneRoot,
                                      const RobotConfig& config,
                                      const QString& projectRoot,
                                      QString* error) {
  runtimeById_.clear();

  if (sceneRoot == nullptr) {
    if (error != nullptr) {
      *error = "Scene root entity is null.";
    }
    return false;
  }

  QHash<QString, RobotLinkConfig> linkById;
  for (const RobotLinkConfig& link : config.links) {
    if (linkById.contains(link.id)) {
      if (error != nullptr) {
        *error = QString("Duplicate link id in scene config: %1").arg(link.id);
      }
      return false;
    }
    linkById.insert(link.id, link);
  }

  QHash<QString, Qt3DCore::QEntity*> originEntityById;
  QHash<QString, Qt3DCore::QEntity*> jointEntityById;
  QSet<QString> pendingIds;
  for (const RobotLinkConfig& link : config.links) {
    pendingIds.insert(link.id);
  }

  while (!pendingIds.isEmpty()) {
    bool progress = false;
    const QList<QString> currentPending = pendingIds.values();

    for (const QString& linkId : currentPending) {
      const RobotLinkConfig link = linkById.value(linkId);

      Qt3DCore::QEntity* parentEntity = sceneRoot;
      if (!link.parent.isEmpty()) {
        if (!jointEntityById.contains(link.parent)) {
          continue;
        }
        parentEntity = jointEntityById.value(link.parent);
      }

      auto* originEntity = new Qt3DCore::QEntity(parentEntity);
      auto* originTransform = new Qt3DCore::QTransform(originEntity);
      originTransform->setTranslation(link.jointOriginXyz);
      originTransform->setRotation(QQuaternion::fromEulerAngles(link.jointOriginRpyDeg));
      originEntity->addComponent(originTransform);

      auto* jointEntity = new Qt3DCore::QEntity(originEntity);
      auto* jointTransform = new Qt3DCore::QTransform(jointEntity);
      jointEntity->addComponent(jointTransform);

      const QString meshPath = QDir(projectRoot).absoluteFilePath(link.meshPath);
      RobotEntityFactory::createMeshEntity(jointEntity, QUrl::fromLocalFile(meshPath));

      LinkRuntime runtime;
      runtime.originEntity = originEntity;
      runtime.jointEntity = jointEntity;
      runtime.jointTransform = jointTransform;
      runtime.axis = link.jointAxis.lengthSquared() < 1e-6f ? QVector3D(0.0f, 0.0f, 1.0f)
                                                             : link.jointAxis.normalized();
      runtime.offsetDeg = static_cast<float>(link.jointOffsetDeg);

      runtimeById_.insert(link.id, runtime);
      originEntityById.insert(link.id, originEntity);
      jointEntityById.insert(link.id, jointEntity);
      pendingIds.remove(link.id);
      progress = true;

      setJointAngleDeg(link.id, 0.0f);
    }

    if (!progress) {
      if (error != nullptr) {
        *error = "Failed to resolve scene hierarchy. Check parent links for loops or missing references.";
      }
      return false;
    }
  }

  return true;
}

void RobotSceneController::setJointAngleDeg(const QString& linkId, float angleDeg) {
  if (!runtimeById_.contains(linkId)) {
    return;
  }

  LinkRuntime& runtime = runtimeById_[linkId];
  const float finalAngle = angleDeg + runtime.offsetDeg;
  runtime.jointTransform->setRotation(QQuaternion::fromAxisAndAngle(runtime.axis, finalAngle));
}

QStringList RobotSceneController::linkIds() const {
  QStringList ids = runtimeById_.keys();
  ids.sort();
  return ids;
}

}  // namespace ur5
