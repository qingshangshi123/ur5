#include "view/robot_entity_factory.h"

#include <QColor>

#include <Qt3DCore/QEntity>
#include <Qt3DCore/QTransform>
#include <Qt3DExtras/QPhongMaterial>
#include <Qt3DRender/QMesh>

namespace ur5 {

Qt3DCore::QEntity* RobotEntityFactory::createMeshEntity(Qt3DCore::QEntity* parent, const QUrl& meshSource) {
  auto* entity = new Qt3DCore::QEntity(parent);

  auto* mesh = new Qt3DRender::QMesh(entity);
  mesh->setSource(meshSource);

  auto* transform = new Qt3DCore::QTransform(entity);

  auto* material = new Qt3DExtras::QPhongMaterial(entity);
  material->setAmbient(QColor(70, 80, 95));
  material->setDiffuse(QColor(105, 120, 145));
  material->setSpecular(QColor(205, 210, 220));
  material->setShininess(35.0f);

  entity->addComponent(mesh);
  entity->addComponent(transform);
  entity->addComponent(material);

  return entity;
}

}  // namespace ur5
