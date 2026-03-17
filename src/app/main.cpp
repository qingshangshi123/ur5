#include <QApplication>

#include "app/digital_twin_window.h"

int main(int argc, char* argv[]) {
  QApplication app(argc, argv);

  ur5::DigitalTwinWindow window;
  window.show();

  return app.exec();
}
