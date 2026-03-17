#pragma once

#include <QUrl>

namespace Qt3DCore {
class QEntity;
}

namespace ur5 {

class RobotEntityFactory {
 public:
  static Qt3DCore::QEntity* createMeshEntity(Qt3DCore::QEntity* parent, const QUrl& meshSource);
};

}  // namespace ur5
