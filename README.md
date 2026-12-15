# TurtleBot3 导航考核

RoboMaster 算法组 · 导航方向 · 阶段二：**仿真建图 + 自主导航 + 自动发 goal**

> 本仓库是导航考核的完整工作空间，包含环境搭建、SLAM 建图、Nav2 导航、以及一个 C++ 编写的自动发 goal（巡逻）节点。

---

## 一、环境

| 组件 | 版本 |
|------|------|
| 系统 | Ubuntu 24.04 |
| ROS2 | Jazzy |
| 仿真 | Gazebo Harmonic 8.15（ros_gz） |
| SLAM | slam_toolbox 2.8.5 |
| 导航 | Nav2（nav2_bringup 全套） |
| 机器人 | TurtleBot3 Burger（仿真） |

`~/.bashrc` 需要以下配置（缺一不可）：

```bash
source /opt/ros/jazzy/setup.bash
export TURTLEBOT3_MODEL=burger
source ~/turtlebot3_ws/install/setup.bash
export GZ_IP=127.0.0.1   # 关键：否则 gz-transport 发现失败，Gazebo 黑屏
```

---

## 二、目录结构

```
turtlebot3_ws/
├── src/
│   ├── turtlebot3/          # 官方 TurtleBot3 仓库（3 个仓库合并）
│   ├── turtlebot3_msgs/     # 消息定义
│   ├── turtlebot3_simulations/  # Gazebo 仿真 + 建图 + 导航
│   └── goal_sender/         # 【自写】自动发 goal 节点（C++，巡逻版）
├── docs/
│   └── troubleshooting.md   # 一路踩坑记录（11 条）
└── README.md
```

---

## 三、快速开始

### 0. 首次编译

```bash
cd ~/turtlebot3_ws
colcon build --symlink-install --cmake-args -DCMAKE_PREFIX_PATH="/opt/ros/jazzy:${CMAKE_PREFIX_PATH}"
```

### 1. 启动仿真

```bash
ros2 launch turtlebot3_gazebo turtlebot3_world.launch.py
```

### 2. 建图（slam_toolbox）

```bash
# 终端2：启动建图
ros2 launch slam_toolbox online_async_launch.py use_sim_time:=true

# 终端3：键盘遥控（先切英文输入法！）
ros2 run turtlebot3_teleop teleop_keyboard

# 建图完成后保存地图
ros2 run nav2_map_server map_saver_cli -f ~/map
```

> ⚠️ 建图时**极慢速、绝不撞墙、走走停停**，否则轮子打滑 → odom 漂移 → 地图膨胀/重影（详见 `docs/troubleshooting.md` 第 9 条）。

### 3. 导航（Nav2）

```bash
# 关掉 slam_toolbox 和 teleop，仿真保持运行
ros2 launch turtlebot3_navigation2 navigation2.launch.py use_sim_time:=true
```

启动后需要**手动激活导航节点**（lifecycle 卡在 inactive，这是常见坑）：

```bash
ros2 lifecycle set /planner_server activate
ros2 lifecycle set /bt_navigator activate
ros2 lifecycle set /behavior_server activate
ros2 lifecycle set /velocity_smoother activate
# 其余同理：smoother_server / waypoint_follower / collision_monitor
```

然后在 RViz 里：**2D Pose Estimate**（初始定位）→ **2D Goal Pose**（发目标点）。

### 4. 自动发 goal（巡逻节点，自写）

```bash
ros2 run goal_sender demo02_sender_goal
```

功能：每 12 秒自动发一个目标点，顺时针绕九宫格正中间障碍物（map 坐标约 `(2.03, 0.50)`）巡逻：

```
上(2.03, 1.10) → 右(2.55, 0.50) → 下(2.03, -0.10) → 左(1.50, 0.50) → 循环
```

---

## 四、自动发 goal 节点设计（goal_sender）

- **语言**：C++（考核加分项，额外 +1）
- **架构**：`Sender` 类继承 `rclcpp::Node`
  - 构造函数：创建发布者（`/goal_pose` 话题，PoseStamped 类型）+ 定时器（12s）+ 初始化 4 个巡逻点（`p` 为局部变量，`push_back` 进 `goals_`）
  - `on_timer()` 回调：每 12 秒 `publish(goals_[index_])` → `index_++` → 到末尾回 0
  - 成员变量：`goals_`（vector，存 4 个点）、`index_`（当前点下标）、`publisher_`、`timer_`
- **通信方式**：话题发布（简单版），进阶可改 Action（`NavigateToPose`）拿到达结果

---

## 五、踩坑记录

完整的问题 + 解决办法见 **[docs/troubleshooting.md](docs/troubleshooting.md)**，共 11 条，涵盖：

1. 编译期：gz-sim8 找不到、dynamixel-sdk 缺失
2. 运行期：Gazebo 黑屏（GZ_IP）、TURTLEBOT3_MODEL、workspace 未 source
3. 建图/导航：Nav2 节点未激活、odom 漂移、teleop 输入法拦截、消息类型不匹配
4. 无害告警：gz_frame_id、UserCommands

---

## 六、待优化

- [ ] 自己建图质量（当前有 odom 漂移，暂用官方标准地图）
- [ ] 自动发 goal 改用 Action，拿到"到达"反馈（不用固定 10s 盲发）
- [ ] 视觉阶段（bevy_robomaster_simulator）

---

## 七、版权与致谢

本仓库包含两部分代码：

- **自写代码**（`src/goal_sender/`、`docs/`、`README.md`）：© zhulya606，本仓库维护者编写。
- **TurtleBot3 官方代码**（`src/turtlebot3/`、`src/turtlebot3_msgs/`、`src/turtlebot3_simulations/`）：© ROBOTIS, LTD.，遵循 **Apache License 2.0**（详见各目录内的 `LICENSE` 文件）。

官方仓库来源：https://github.com/ROBOTIS-GIT/turtlebot3

---

> 本 README 由 Claude 协助生成，用户在此基础上补充学习感悟。
