#pragma once

#include <array>
#include <memory>

#include <QMainWindow>

#include "comm/robot_control_interface.h"
#include "comm/robot_monitor_thread.h"
#include "config/robot_config_loader.h"
#include "model/calibration_store.h"
#include "model/joint_data_adapter.h"
#include "model/trajectory_recorder.h"
#include "view/robot_scene_controller.h"

class QLabel;
class QLineEdit;
class QPushButton;
class QSlider;
class QComboBox;
class QSpinBox;
class QTimer;

namespace Qt3DCore {
class QEntity;
}

namespace Qt3DExtras {
class Qt3DWindow;
}

namespace ur5 {

class DigitalTwinWindow : public QMainWindow {
  Q_OBJECT

 public:
  explicit DigitalTwinWindow(QWidget* parent = nullptr);
  ~DigitalTwinWindow() override;

 private slots:
  void onConnectClicked();
  void onDisconnectClicked();
  void onModeChanged(int index);
  void onJointSliderChanged(int index, int value);

  void onConnectionStateChanged(bool connected, const QString& message);
  void onJointStateReceived(ur5::JointArray jointRadians, qint64 timestampNs, quint64 sequence);
  void onRenderTick();

  void onCaptureZeroClicked();
  void onResetZeroClicked();

  void onStartRecordingClicked();
  void onStopRecordingClicked();
  void onExportRecordingClicked();

  void onP5MoveJStubClicked();

 private:
  bool initialize();
  bool loadConfig(QString* error);
  bool buildScene(QString* error);
  void buildUi();

  void setManualSlidersFromAngles(const std::array<double, 6>& anglesDeg);
  void applyAnglesToScene(const std::array<double, 6>& anglesDeg);
  void rebuildAdapterConfig();
  void updateStatusLabels();

  std::array<double, 6> currentSensorDeg() const;
  qint64 steadyNowNs() const;

 private:
  QString projectRoot_;
  QString configPath_;
  QString calibrationPath_;
  QString trajectoryPath_;

  RobotConfig config_;
  RobotConfigLoader configLoader_;
  std::unique_ptr<CalibrationStore> calibrationStore_;

  JointDataAdapter adapter_;
  RobotSceneController sceneController_;
  RobotMonitorThread monitorThread_;
  RobotControlInterface controlStub_;
  TrajectoryRecorder recorder_;

  Qt3DCore::QEntity* sceneRoot_{nullptr};
  Qt3DExtras::Qt3DWindow* view3d_{nullptr};
  QWidget* viewContainer_{nullptr};

  QLabel* sceneInfoLabel_{nullptr};
  QLabel* connectionLabel_{nullptr};
  QLabel* metricsLabel_{nullptr};
  QLabel* recordLabel_{nullptr};

  QLineEdit* ipEdit_{nullptr};
  QSpinBox* rtdeHzSpin_{nullptr};
  QSpinBox* renderHzSpin_{nullptr};
  QComboBox* modeCombo_{nullptr};

  QPushButton* connectButton_{nullptr};
  QPushButton* disconnectButton_{nullptr};
  QPushButton* captureZeroButton_{nullptr};
  QPushButton* resetZeroButton_{nullptr};
  QPushButton* startRecordButton_{nullptr};
  QPushButton* stopRecordButton_{nullptr};
  QPushButton* exportRecordButton_{nullptr};
  QPushButton* p5MoveJButton_{nullptr};

  std::array<QSlider*, 6> sliders_{};
  std::array<QLabel*, 6> sliderValueLabels_{};

  QTimer* renderTimer_{nullptr};

  std::array<QString, 6> jointLinkIds_{};
  std::array<double, 6> jointSign_{{1, 1, 1, 1, 1, 1}};
  std::array<double, 6> baseOffsetDeg_{{0, 0, 0, 0, 0, 0}};
  std::array<double, 6> calibrationOffsetDeg_{{0, 0, 0, 0, 0, 0}};

  std::array<double, 6> manualAnglesDeg_{{0, 0, 0, 0, 0, 0}};
  std::array<double, 6> latestSensorRad_{{0, 0, 0, 0, 0, 0}};
  std::array<double, 6> pendingRtdeAnglesDeg_{{0, 0, 0, 0, 0, 0}};
  std::array<double, 6> currentRenderAnglesDeg_{{0, 0, 0, 0, 0, 0}};

  bool rtdeMode_{false};
  bool manualDirty_{true};
  bool pendingRtdeDirty_{false};
  bool hasSensorSample_{false};

  bool isConnected_{false};
  QString connectionMessage_{"未连接"};

  quint64 lastSequence_{0};
  quint64 droppedPackets_{0};
  qint64 latestSampleTimestampNs_{0};
  double latestLatencyMs_{0.0};
};

}  // namespace ur5
