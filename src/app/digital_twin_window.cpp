#include "app/digital_twin_window.h"

#include <algorithm>
#include <chrono>
#include <cmath>

#include <QApplication>
#include <QCoreApplication>
#include <QComboBox>
#include <QDir>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>

#include <Qt3DCore/QEntity>
#include <Qt3DCore/QTransform>
#include <Qt3DExtras/QOrbitCameraController>
#include <Qt3DExtras/Qt3DWindow>
#include <Qt3DRender/QCamera>
#include <Qt3DRender/QCameraLens>
#include <Qt3DRender/QPointLight>

namespace {

constexpr double kRadToDeg = 57.29577951308232;

QString jointDisplayName(int index) {
  return QString("J%1").arg(index + 1);
}

}  // namespace

namespace ur5 {

DigitalTwinWindow::DigitalTwinWindow(QWidget* parent)
    : QMainWindow(parent),
      sceneController_(this),
      monitorThread_(this) {
  setWindowTitle("UR5 数字孪生 - 联调界面");

  if (!initialize()) {
    QTimer::singleShot(0, this, [this]() {
      close();
    });
    return;
  }
}

DigitalTwinWindow::~DigitalTwinWindow() {
  monitorThread_.stop();
}

bool DigitalTwinWindow::initialize() {
  projectRoot_ = findProjectRoot(QCoreApplication::applicationDirPath());
  if (projectRoot_.isEmpty()) {
    QMessageBox::critical(this,
                          "UR5 数字孪生",
                          "无法定位项目根目录。需要同时存在 CMakeLists.txt 和 config/robot_ur5.json。");
    return false;
  }

  configPath_ = QDir(projectRoot_).absoluteFilePath("config/robot_ur5.json");
  calibrationPath_ = QDir(projectRoot_).absoluteFilePath("config/calibration_offsets.json");
  trajectoryPath_ = QDir(projectRoot_).absoluteFilePath("data/trajectory/trajectory_latest.csv");

  QString error;
  if (!loadConfig(&error)) {
    QMessageBox::critical(this, "UR5 数字孪生", error);
    return false;
  }

  calibrationStore_ = std::make_unique<CalibrationStore>(calibrationPath_);
  if (!calibrationStore_->loadOffsetsDeg(&calibrationOffsetDeg_, &error)) {
    QMessageBox::warning(this,
                         "UR5 数字孪生",
                         QString("校准文件加载失败，将使用全零偏置。\n%1").arg(error));
    calibrationOffsetDeg_ = {0, 0, 0, 0, 0, 0};
  }

  rebuildAdapterConfig();

  buildUi();

  if (!buildScene(&error)) {
    QMessageBox::critical(this, "UR5 数字孪生", error);
    return false;
  }

  connect(&monitorThread_, &RobotMonitorThread::connectionStateChanged,
          this, &DigitalTwinWindow::onConnectionStateChanged);
  connect(&monitorThread_, &RobotMonitorThread::jointStateReceived,
          this, &DigitalTwinWindow::onJointStateReceived);

  renderTimer_ = new QTimer(this);
  connect(renderTimer_, &QTimer::timeout, this, &DigitalTwinWindow::onRenderTick);

  const int renderHz = std::max(1, std::min(240, config_.runtime.renderFrequencyHz));
  renderHzSpin_->setValue(renderHz);
  renderTimer_->start(std::max(1, 1000 / renderHz));

  updateStatusLabels();
  return true;
}

bool DigitalTwinWindow::loadConfig(QString* error) {
  if (!configLoader_.loadFromFile(configPath_, &config_, error)) {
    if (error != nullptr) {
      *error = QString("机器人配置加载失败: %1").arg(*error);
    }
    return false;
  }

  if (!configLoader_.validateAssets(config_, projectRoot_, error)) {
    if (error != nullptr) {
      *error = QString("资产/配置校验失败: %1").arg(*error);
    }
    return false;
  }

  for (int i = 0; i < 6; ++i) {
    const JointBindingConfig& joint = config_.joints.at(i);
    jointLinkIds_[i] = joint.linkId;
    jointSign_[i] = joint.sign;
    baseOffsetDeg_[i] = joint.offsetDeg;
  }

  return true;
}

bool DigitalTwinWindow::buildScene(QString* error) {
  sceneRoot_ = new Qt3DCore::QEntity();

  if (!sceneController_.buildScene(sceneRoot_, config_, projectRoot_, error)) {
    if (error != nullptr) {
      *error = QString("场景构建失败: %1").arg(*error);
    }
    return false;
  }

  auto* lightEntity = new Qt3DCore::QEntity(sceneRoot_);
  auto* light = new Qt3DRender::QPointLight(lightEntity);
  light->setColor(QColor(255, 255, 255));
  light->setIntensity(1.3f);
  auto* lightTransform = new Qt3DCore::QTransform(lightEntity);
  lightTransform->setTranslation(QVector3D(2.5f, -2.5f, 2.0f));
  lightEntity->addComponent(light);
  lightEntity->addComponent(lightTransform);

  view3d_->setRootEntity(sceneRoot_);

  Qt3DRender::QCamera* camera = view3d_->camera();
  camera->lens()->setPerspectiveProjection(45.0f, 16.0f / 9.0f, 0.01f, 100.0f);
  camera->setPosition(QVector3D(1.8f, -1.8f, 1.2f));
  camera->setViewCenter(QVector3D(0.0f, 0.0f, 0.2f));

  auto* cameraController = new Qt3DExtras::QOrbitCameraController(sceneRoot_);
  cameraController->setCamera(camera);
  cameraController->setLinearSpeed(15.0f);
  cameraController->setLookSpeed(160.0f);

  applyAnglesToScene(manualAnglesDeg_);

  sceneInfoLabel_->setText(
      QString("场景已就绪：%1 个链接，层级 root->...->link6。\n配置文件：%2")
          .arg(config_.links.size())
          .arg(QDir::toNativeSeparators(configPath_)));

  return true;
}

void DigitalTwinWindow::buildUi() {
  auto* central = new QWidget(this);
  auto* layout = new QHBoxLayout(central);

  auto* leftPanel = new QWidget(central);
  leftPanel->setMinimumWidth(420);
  auto* leftLayout = new QVBoxLayout(leftPanel);

  auto* sceneBox = new QGroupBox("场景信息", leftPanel);
  auto* sceneLayout = new QVBoxLayout(sceneBox);
  sceneInfoLabel_ = new QLabel(sceneBox);
  sceneInfoLabel_->setWordWrap(true);
  sceneLayout->addWidget(sceneInfoLabel_);

  auto* modeBox = new QGroupBox("模式与连接", leftPanel);
  auto* modeLayout = new QFormLayout(modeBox);
  modeCombo_ = new QComboBox(modeBox);
  modeCombo_->addItem("手动调试 (P1)");
  modeCombo_->addItem("RTDE 实时模式 (P2-P4)");

  ipEdit_ = new QLineEdit(config_.runtime.defaultRobotIp, modeBox);
  rtdeHzSpin_ = new QSpinBox(modeBox);
  rtdeHzSpin_->setRange(1, 500);
  rtdeHzSpin_->setValue(config_.runtime.rtdeFrequencyHz);

  renderHzSpin_ = new QSpinBox(modeBox);
  renderHzSpin_->setRange(1, 240);

  connectButton_ = new QPushButton("连接", modeBox);
  disconnectButton_ = new QPushButton("断开", modeBox);

  auto* buttonRow = new QWidget(modeBox);
  auto* buttonLayout = new QHBoxLayout(buttonRow);
  buttonLayout->setContentsMargins(0, 0, 0, 0);
  buttonLayout->addWidget(connectButton_);
  buttonLayout->addWidget(disconnectButton_);

  connectionLabel_ = new QLabel("未连接", modeBox);
  connectionLabel_->setWordWrap(true);

  modeLayout->addRow("模式", modeCombo_);
  modeLayout->addRow("机器人 IP", ipEdit_);
  modeLayout->addRow("RTDE 频率(Hz)", rtdeHzSpin_);
  modeLayout->addRow("渲染频率(Hz)", renderHzSpin_);
  modeLayout->addRow(buttonRow);
  modeLayout->addRow("连接状态", connectionLabel_);

  auto* sliderBox = new QGroupBox("手动关节面板 (P1)", leftPanel);
  auto* sliderLayout = new QGridLayout(sliderBox);

  for (int i = 0; i < 6; ++i) {
    auto* label = new QLabel(jointDisplayName(i), sliderBox);

    auto* slider = new QSlider(Qt::Horizontal, sliderBox);
    slider->setRange(-180, 180);
    slider->setValue(0);

    auto* valueLabel = new QLabel("0 度", sliderBox);
    valueLabel->setMinimumWidth(80);

    sliderLayout->addWidget(label, i, 0);
    sliderLayout->addWidget(slider, i, 1);
    sliderLayout->addWidget(valueLabel, i, 2);

    sliders_[i] = slider;
    sliderValueLabels_[i] = valueLabel;

    connect(slider, &QSlider::valueChanged, this,
            [this, i](int value) { onJointSliderChanged(i, value); });
  }

  auto* calibrationBox = new QGroupBox("校准 (P3)", leftPanel);
  auto* calibrationLayout = new QVBoxLayout(calibrationBox);
  captureZeroButton_ = new QPushButton("将当前姿态设为零位", calibrationBox);
  resetZeroButton_ = new QPushButton("重置零位偏置", calibrationBox);
  calibrationLayout->addWidget(captureZeroButton_);
  calibrationLayout->addWidget(resetZeroButton_);

  auto* runtimeBox = new QGroupBox("运行指标 (P4)", leftPanel);
  auto* runtimeLayout = new QVBoxLayout(runtimeBox);
  metricsLabel_ = new QLabel(runtimeBox);
  metricsLabel_->setWordWrap(true);
  runtimeLayout->addWidget(metricsLabel_);

  auto* p5Box = new QGroupBox("P5 可选扩展", leftPanel);
  auto* p5Layout = new QVBoxLayout(p5Box);
  startRecordButton_ = new QPushButton("开始轨迹录制", p5Box);
  stopRecordButton_ = new QPushButton("停止录制", p5Box);
  exportRecordButton_ = new QPushButton("导出 CSV", p5Box);
  p5MoveJButton_ = new QPushButton("发送 MoveJ（占位）", p5Box);
  recordLabel_ = new QLabel("录制器空闲", p5Box);
  recordLabel_->setWordWrap(true);
  p5Layout->addWidget(startRecordButton_);
  p5Layout->addWidget(stopRecordButton_);
  p5Layout->addWidget(exportRecordButton_);
  p5Layout->addWidget(p5MoveJButton_);
  p5Layout->addWidget(recordLabel_);

  leftLayout->addWidget(sceneBox);
  leftLayout->addWidget(modeBox);
  leftLayout->addWidget(sliderBox);
  leftLayout->addWidget(calibrationBox);
  leftLayout->addWidget(runtimeBox);
  leftLayout->addWidget(p5Box);
  leftLayout->addStretch(1);

  view3d_ = new Qt3DExtras::Qt3DWindow();
  viewContainer_ = QWidget::createWindowContainer(view3d_, central);
  viewContainer_->setMinimumSize(960, 640);

  layout->addWidget(leftPanel);
  layout->addWidget(viewContainer_, 1);

  setCentralWidget(central);
  resize(1500, 900);

  connect(modeCombo_, &QComboBox::currentIndexChanged, this, &DigitalTwinWindow::onModeChanged);
  connect(connectButton_, &QPushButton::clicked, this, &DigitalTwinWindow::onConnectClicked);
  connect(disconnectButton_, &QPushButton::clicked, this, &DigitalTwinWindow::onDisconnectClicked);
  connect(captureZeroButton_, &QPushButton::clicked, this, &DigitalTwinWindow::onCaptureZeroClicked);
  connect(resetZeroButton_, &QPushButton::clicked, this, &DigitalTwinWindow::onResetZeroClicked);
  connect(startRecordButton_, &QPushButton::clicked, this, &DigitalTwinWindow::onStartRecordingClicked);
  connect(stopRecordButton_, &QPushButton::clicked, this, &DigitalTwinWindow::onStopRecordingClicked);
  connect(exportRecordButton_, &QPushButton::clicked, this, &DigitalTwinWindow::onExportRecordingClicked);
  connect(p5MoveJButton_, &QPushButton::clicked, this, &DigitalTwinWindow::onP5MoveJStubClicked);
  connect(renderHzSpin_, &QSpinBox::valueChanged, this,
          [this](int hz) {
            if (renderTimer_ != nullptr) {
              renderTimer_->start(std::max(1, 1000 / std::max(1, hz)));
            }
          });
}

void DigitalTwinWindow::setManualSlidersFromAngles(const std::array<double, 6>& anglesDeg) {
  for (int i = 0; i < 6; ++i) {
    const int rounded = static_cast<int>(std::round(anglesDeg[i]));
    QSignalBlocker blocker(sliders_[i]);
    sliders_[i]->setValue(rounded);
    sliderValueLabels_[i]->setText(QString("%1 度").arg(rounded));
    manualAnglesDeg_[i] = rounded;
  }
  manualDirty_ = true;
}

void DigitalTwinWindow::applyAnglesToScene(const std::array<double, 6>& anglesDeg) {
  for (int i = 0; i < 6; ++i) {
    sceneController_.setJointAngleDeg(jointLinkIds_[i], static_cast<float>(anglesDeg[i]));
  }
  currentRenderAnglesDeg_ = anglesDeg;
}

void DigitalTwinWindow::rebuildAdapterConfig() {
  JointAdapterConfig adapterConfig;

  for (int i = 0; i < 6; ++i) {
    adapterConfig.sign[i] = jointSign_[i];
    adapterConfig.offsetDeg[i] = baseOffsetDeg_[i] + calibrationOffsetDeg_[i];
  }

  adapter_.setConfig(adapterConfig);
}

void DigitalTwinWindow::updateStatusLabels() {
  connectionLabel_->setText(connectionMessage_);

  const QString modeText = rtdeMode_ ? "RTDE 实时" : "手动";
  const QString metrics = QString("模式: %1\n连接: %2\n最新序号: %3\n丢包: %4\n延迟: %5 ms")
                              .arg(modeText)
                              .arg(isConnected_ ? "已连接" : "未连接")
                              .arg(lastSequence_)
                              .arg(droppedPackets_)
                              .arg(QString::number(latestLatencyMs_, 'f', 2));
  metricsLabel_->setText(metrics);

  const QString recordState = recorder_.isRecording() ? "录制中" : "空闲";
  recordLabel_->setText(
      QString("录制器: %1\n样本数: %2\nCSV: %3")
          .arg(recordState)
          .arg(recorder_.sampleCount())
          .arg(QDir::toNativeSeparators(trajectoryPath_)));
}

std::array<double, 6> DigitalTwinWindow::currentSensorDeg() const {
  std::array<double, 6> sensorDeg{};
  for (int i = 0; i < 6; ++i) {
    sensorDeg[i] = latestSensorRad_[i] * kRadToDeg;
  }
  return sensorDeg;
}

qint64 DigitalTwinWindow::steadyNowNs() const {
  return static_cast<qint64>(
      std::chrono::duration_cast<std::chrono::nanoseconds>(
          std::chrono::steady_clock::now().time_since_epoch())
          .count());
}

void DigitalTwinWindow::onConnectClicked() {
  monitorThread_.start(ipEdit_->text().trimmed(), rtdeHzSpin_->value());
}

void DigitalTwinWindow::onDisconnectClicked() {
  monitorThread_.stop();
}

void DigitalTwinWindow::onModeChanged(int index) {
  rtdeMode_ = (index == 1);

  for (QSlider* slider : sliders_) {
    slider->setEnabled(!rtdeMode_);
  }

  if (!rtdeMode_) {
    manualDirty_ = true;
  }

  updateStatusLabels();
}

void DigitalTwinWindow::onJointSliderChanged(int index, int value) {
  if (index < 0 || index >= 6) {
    return;
  }

  manualAnglesDeg_[static_cast<size_t>(index)] = value;
  sliderValueLabels_[static_cast<size_t>(index)]->setText(QString("%1 度").arg(value));
  manualDirty_ = true;
}

void DigitalTwinWindow::onConnectionStateChanged(bool connected, const QString& message) {
  isConnected_ = connected;
  connectionMessage_ = message;
  updateStatusLabels();
}

void DigitalTwinWindow::onJointStateReceived(ur5::JointArray jointRadians, qint64 timestampNs, quint64 sequence) {
  latestSensorRad_ = jointRadians;
  hasSensorSample_ = true;
  latestSampleTimestampNs_ = timestampNs;

  if (lastSequence_ > 0 && sequence > (lastSequence_ + 1)) {
    droppedPackets_ += (sequence - lastSequence_ - 1);
  }
  lastSequence_ = sequence;

  if (timestampNs > 0) {
    latestLatencyMs_ = static_cast<double>(steadyNowNs() - timestampNs) / 1e6;
  }

  pendingRtdeAnglesDeg_ = adapter_.toRenderDegrees(jointRadians);
  pendingRtdeDirty_ = true;
}

void DigitalTwinWindow::onRenderTick() {
  if (rtdeMode_) {
    if (pendingRtdeDirty_) {
      applyAnglesToScene(pendingRtdeAnglesDeg_);
      pendingRtdeDirty_ = false;
    }
  } else if (manualDirty_) {
    applyAnglesToScene(manualAnglesDeg_);
    manualDirty_ = false;
  }

  if (recorder_.isRecording()) {
    recorder_.addSample(steadyNowNs(), currentRenderAnglesDeg_);
  }

  updateStatusLabels();
}

void DigitalTwinWindow::onCaptureZeroClicked() {
  if (!hasSensorSample_) {
    QMessageBox::warning(this, "校准", "尚未接收到 RTDE 数据，请先连接并接收关节数据。");
    return;
  }

  const std::array<double, 6> sensorDeg = currentSensorDeg();

  for (int i = 0; i < 6; ++i) {
    calibrationOffsetDeg_[i] = -(jointSign_[i] * sensorDeg[i] + baseOffsetDeg_[i]);
  }

  rebuildAdapterConfig();
  pendingRtdeAnglesDeg_ = adapter_.toRenderDegrees(latestSensorRad_);
  pendingRtdeDirty_ = true;

  QString error;
  if (!calibrationStore_->saveOffsetsDeg(calibrationOffsetDeg_, &error)) {
    QMessageBox::warning(this, "校准", QString("保存校准失败：%1").arg(error));
    return;
  }

  QMessageBox::information(this,
                           "校准",
                           QString("零位偏置已采集并保存到：\n%1")
                               .arg(QDir::toNativeSeparators(calibrationPath_)));
}

void DigitalTwinWindow::onResetZeroClicked() {
  calibrationOffsetDeg_ = {0, 0, 0, 0, 0, 0};
  rebuildAdapterConfig();

  QString error;
  if (!calibrationStore_->saveOffsetsDeg(calibrationOffsetDeg_, &error)) {
    QMessageBox::warning(this, "校准", QString("保存重置偏置失败：%1").arg(error));
    return;
  }

  QMessageBox::information(this,
                           "校准",
                           QString("校准偏置已重置并保存到：\n%1")
                               .arg(QDir::toNativeSeparators(calibrationPath_)));
}

void DigitalTwinWindow::onStartRecordingClicked() {
  recorder_.clear();
  recorder_.start();
  updateStatusLabels();
}

void DigitalTwinWindow::onStopRecordingClicked() {
  recorder_.stop();
  updateStatusLabels();
}

void DigitalTwinWindow::onExportRecordingClicked() {
  QString error;
  if (!recorder_.saveCsv(trajectoryPath_, &error)) {
    QMessageBox::warning(this, "轨迹导出", error);
    return;
  }

  QMessageBox::information(this,
                           "轨迹导出",
                           QString("已保存 %1 个样本到：\n%2")
                               .arg(recorder_.sampleCount())
                               .arg(QDir::toNativeSeparators(trajectoryPath_)));
}

void DigitalTwinWindow::onP5MoveJStubClicked() {
  QString error;
  const bool ok = controlStub_.sendMoveJ(latestSensorRad_, 0.5, 0.5, &error);
  if (ok) {
    QMessageBox::information(this, "P5 MoveJ", "MoveJ 指令已发送。");
    return;
  }

  QMessageBox::information(this, "P5 MoveJ", error);
}

}  // namespace ur5
