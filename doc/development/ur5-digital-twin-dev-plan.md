# UR5 Digital Twin 开发流程与模块规划

## 1. 当前项目状态（基于仓库现状）

### 1.1 已有基础
- 已完成 CMake + Qt6 + ur_rtde 的工程集成，`3rdparty/ur_rtde` 可作为子项目编译。
- 已有资产目录：`assets/meshes` 包含 7 个 STL（`base_link` + `Link1`~`Link6`）。
- 已有 URDF：`assets/urdf/24105_Support.SLDASM.urdf`，可用于提取关节层级和初始变换。
- 目前 `src/main.cpp` 仍是“环境检查 UI”，尚未进入实时同步开发。

### 1.2 关键风险（建议优先处理）
- URDF 中存在命名不一致：`Link1 `（尾部空格）与 `Link1 .STL`（文件名含空格）和实际网格文件 `Link1.STL` 不一致。
- URDF 中所有 `joint limit` 为 `0~0`，说明该 URDF 不可直接作为运动学约束来源。
- 是否与 UR 官方 DH 零位一致仍未知，必须做零位校准流程。

## 2. 推荐总体架构（与你设想对齐并可落地）

```text
UR5 Controller
   | RTDE (125Hz / 500Hz)
   v
[RobotMonitorThread]
   | emits JointState(rad, timestamp, seq)
   v
[JointDataAdapter]
   | rad->deg, axis map, offset, optional smoothing
   v
[RobotSceneController]
   | set joint transforms
   v
[Qt3D Scene Graph]
```

### 2.1 模块职责
- 通信模块（Driver Layer）
  - 仅负责连接、接收、重连、基础状态监控。
  - 运行在独立线程，不做渲染逻辑。
- 数据转换模块（Adapter Layer）
  - 统一做单位、坐标轴、零位 offset 转换。
  - 输入输出固定结构，避免 UI 直接依赖 RTDE 原始数据。
- 渲染模块（Visualization Layer）
  - 只消费“渲染友好数据”。
  - 使用场景树父子关系完成 FK 级联。
- 资源模块（Asset Layer）
  - 管理模型路径、link 与 joint 映射、默认姿态、材质。

## 3. 分阶段开发流程（建议执行顺序）

## P0：工程骨架与资产规范化
**目标**：先消除“后续必炸点”。

交付物：
- 统一模型命名（建议全部无空格、全小写或统一驼峰）。
- 新增资产映射配置（如 `config/robot_ur5.json`），显式定义：
  - link 名称
  - mesh 路径
  - 父子关系
  - 旋转轴（本地轴）
  - 初始角 offset（deg）
- 在程序启动时做资产完整性检查（缺文件即报错）。

验收标准：
- 不接机器人时，程序可加载所有 mesh 并构建完整场景树。

## P1：静态场景与手动关节驱动
**目标**：先证明模型层级和旋转轴正确。

交付物：
- `Qt3D` 视图 + 7 个 link 实体。
- `Root -> base -> link1 -> ... -> link6` 的层级树。
- 调试面板（滑条或快捷键）可手动设置 6 轴角度。

验收标准：
- 每个关节单独转动时，模型绕预期轴转动且子链跟随。
- 肩关节转 90 度时，后续链条表现符合预期，不出现“绕远点乱飞”。

## P2：RTDE 只读接入（线程化）
**目标**：先拿到稳定实时数据，再谈渲染。

交付物：
- `RobotMonitorThread`（`QThread` 或 worker + `moveToThread`）
- 接口：
  - `start(ip, frequency_hz)`
  - `stop()`
  - `signal jointStateReceived(std::array<double,6>, qint64 ts_ns, uint64 seq)`
  - `signal connectionStateChanged(...)`
- 异常策略：断线重连、超时告警、退出安全停止。

验收标准：
- 可持续接收 `actual_q`，并稳定运行 30 分钟无崩溃。
- 断网后可自动恢复（或明确提示并可手动重连）。

## P3：数据适配与校准
**目标**：让真实关节角正确映射到 3D 关节角。

交付物：
- `JointDataAdapter`：
  - `rad -> deg`
  - 轴向符号映射（+/-）
  - 坐标系映射（若场景非 UR 基座坐标）
  - `render_angle[i] = sign[i] * sensor_deg[i] + offset_deg[i]`
- 校准模式：
  - 机器人置于“基准姿态”
  - 一键记录当前 `actual_q`
  - 计算并保存 `offset_deg`

验收标准：
- 标准姿态下模型与实机姿态误差可控（先目标 < 3 deg，后续可收敛到 < 1 deg）。

## P4：实时联调与性能收敛
**目标**：实机动作与数字孪生稳定同步。

交付物：
- 主循环策略：
  - 采集频率：按控制器能力（CB3 常见 125Hz，e-Series 可更高）
  - 渲染频率：60Hz（UI 刷新节流）
  - 最新值覆盖策略（防止队列堆积）
- 可视化状态栏：延迟、丢包计数、连接状态。

验收标准：
- 肉眼同步延迟可接受（通常 < 80ms 体感较好）。
- UI 无明显卡顿，CPU/GPU 占用合理。

## P5（可选）：控制闭环与扩展
**目标**：从“看得见”升级到“可控可诊断”。

可选能力：
- `RTDEControlInterface` 下发 MoveJ/ServoJ（需严格安全策略）。
- 轨迹录制/回放。
- 末端工具、工件、碰撞盒可视化。
- 多机器人实例管理。

## 4. 建议新增的代码结构

```text
src/
  app/
    main.cpp
  comm/
    robot_monitor_thread.h/.cpp
    rtde_client_wrapper.h/.cpp
  model/
    joint_state.h
    joint_data_adapter.h/.cpp
    calibration_store.h/.cpp
  view/
    robot_scene_controller.h/.cpp
    robot_entity_factory.h/.cpp
  config/
    robot_config_loader.h/.cpp
```

职责边界：
- `comm/*` 不引用 Qt3D。
- `view/*` 不直接调用 RTDE API。
- `model/*` 只做纯数据和变换逻辑，便于单元测试。

## 5. 你现在最该先做的事（优先级）

1. 完成 P0：资产命名一致化 + 配置化映射。
2. 完成 P1：让 7 段模型在 Qt3D 中按层级正确转起来。
3. 完成 P2：拉起 RTDE 线程并稳定收数（先打印日志，不连渲染）。
4. 完成 P3：做 `sign + offset` 校准，把实机角度映射到模型。
5. 完成 P4：联调刷新策略与重连策略，形成可演示版本。

## 6. 开发清单（可直接转任务）

### 必做（MVP）
- [ ] 资产与关节映射配置文件（含 offset/sign/axis）。
- [ ] Qt3D 场景树 + 7 link 加载。
- [ ] 手动关节调试 UI。
- [ ] RTDE 线程化接收 `actual_q`。
- [ ] Adapter 转换链（rad->deg、坐标映射、offset）。
- [ ] 信号槽联调（通信线程 -> UI线程）。
- [ ] 连接状态与错误提示。

### 建议做（稳定性）
- [ ] 自动重连与心跳监控。
- [ ] 配置持久化（IP、频率、offset）。
- [ ] 日志分级（info/warn/error）。
- [ ] 基础单元测试（Adapter、配置加载、校准计算）。

### 可后置（增强）
- [ ] 轨迹录制/回放。
- [ ] 末端工具坐标与 TCP 路径显示。
- [ ] 动作指令下发与安全互锁。

## 7. 关键技术决策建议

- 渲染框架：当前工程已启用 Qt3D，建议先用 Qt3D 做到闭环；后续若要更强 UI 表现再评估 Qt Quick 3D。
- 线程模型：推荐“RTDE worker 对象 + moveToThread”而非继承式 `QThread`，可维护性更好。
- 更新策略：通信高频、渲染限频，采用“最新状态覆盖”避免 UI 积压。
- 数据源：URDF 用于参考层级与初始位姿，不直接信任其运动约束（当前导出数据存在占位值）。

## 8. 验收定义（演示版）

满足以下条件即可定义为“第一版完成”：
- 程序启动后可显示完整 UR5 模型。
- 可连接指定 IP 的 UR5，并实时读取 6 轴角度。
- 实机运动时，数字模型同步运动且姿态一致性可接受。
- 断开网络后有明确状态提示，恢复后可继续同步。
