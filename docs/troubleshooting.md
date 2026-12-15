# TurtleBot3 仿真环境：问题与解决记录

> RoboMaster 算法组导航考核 · 阶段二（仿真建图 + 自主导航）
> 环境：Ubuntu 24.04 + ROS2 Jazzy + Gazebo Harmonic 8.15（ros_gz）

---

## ⭐ 我的踩坑经验（人话版，先看这里）

1. 写好的节点代码，一定要保存（Ctrl+S）

2. Gazebo 黑屏（渲染打不开）——直接把下面这段提示词丢给 AI，让它排查解决：

   > 我的 ROS2 Gazebo 仿真黑屏了：窗口能打开但 3D 视口不渲染、机器人不出现、终端 create 节点一直刷 "Requesting list of world names"。环境是 Ubuntu 24.04 + ROS2 Jazzy + Gazebo Harmonic。请帮我排查是不是 gz-transport 的进程间发现（discovery）在 WiFi/多网卡/IPv6 下失败了，并给出解决办法（提示：可以试 `export GZ_IP=127.0.0.1` 强制走回环地址）。

3. slam建图时，千万不要撞墙，可以打开RViz实时查看已构建的地图

4. 发送移动指令时，发现车不动，要先把输入法改成英文，再点击一下那个终端窗口，然后发送指令

---

## 一、编译阶段（colcon build）

### 1. `turtlebot3_gazebo` 找不到 gz-sim8 / gazebo 相关 CMake 包

- **现象**：`colcon build` 时 `turtlebot3_gazebo` 报找不到 gz-sim8（Gazebo Sim 8）。
- **原因**：Gazebo 的 vendor 库装在 `/opt/ros/jazzy/opt/gz_*_vendor` 下。`source /opt/ros/jazzy/setup.bash` 虽然已把 gz 路径注入 `CMAKE_PREFIX_PATH`，但 colcon 默认不把这个变量传给 cmake。
- **解决**：
  ```bash
  source /opt/ros/jazzy/setup.bash
  export CMAKE_PREFIX_PATH="/opt/ros/jazzy:${CMAKE_PREFIX_PATH}"
  colcon build --symlink-install --cmake-args -DCMAKE_PREFIX_PATH="$CMAKE_PREFIX_PATH"
  ```

### 2. `turtlebot3_node` 缺 dynamixel-sdk

- **现象**：`turtlebot3_node` 编译报缺 `dynamixel-sdk`。
- **原因**：真机舵机驱动的构建依赖（仿真用不到，但构建时需要）。
- **解决**：`sudo apt install ros-jazzy-dynamixel-sdk`

---

## 二、运行阶段（ros2 launch）

### 3. Gazebo 窗口黑屏 / 机器人不出现（核心问题）

- **现象**：`ros2 launch turtlebot3_gazebo empty_world.launch.py` 后窗口能打开，但 3D 视口空白，终端里 `create` 节点一直刷 `Requesting list of world names`，机器人永远不出现。
- **原因**：Gazebo 的 gz-transport 进程间发现（discovery）机制在 WiFi + 多网卡 + IPv6 双栈环境下失败。server 本身起来了，但 GUI / spawn 节点 / CLI 工具都连不上它。
- **排查过程**：
  1. `gz sim -s -r -v4 empty_world.world`（只跑 server）单独运行正常，日志显示 `Serving world names on [/gazebo/worlds]` → server 没问题。
  2. 但 `gz service -l` 返回空、直连 `/gazebo/worlds` 服务超时 → 客户端连不上 server，是 transport 层发现失败，不是 GPU/渲染引擎问题。
- **解决**：强制 gz-transport 走回环地址：
  ```bash
  export GZ_IP=127.0.0.1
  ```
  加完后 `gz service -l` 立刻列出全部服务，spawn 显示 `Entity creation successful`。

### 4. spawn 报 `KeyError: 'TURTLEBOT3_MODEL'`

- **现象**：launch 直接报错退出。
- **原因**：`spawn_turtlebot3.launch.py` 里 `os.environ['TURTLEBOT3_MODEL']` 直接读环境变量，未设置即抛 KeyError。
- **解决**：`export TURTLEBOT3_MODEL=burger`

### 5. 找不到 `turtlebot3_gazebo` 包

- **现象**：`ros2 launch turtlebot3_gazebo ...` 报 package not found。
- **解决**：先 source 工作空间的安装目录：
  ```bash
  source ~/turtlebot3_ws/install/setup.bash
  ```

---

## 三、无害告警（可忽略，不影响仿真）

### 6. `gz_frame_id ... not defined in SDF`

- 模型加载时出现。`gz_frame_id` 是 ros_gz 的扩展元素，sdformat 按原始元素处理，功能正常。

### 7. `[Err] [UserCommands.cc:1318] Unable to update the pose for entity id:[0]`

- 两类实体名：
  - `name[fe3d96fb-370f-...]`：Fuel 下载模型（地面/太阳）的实例，UUID 命名。
  - `name[scene::GizmoVisual(N)]`：GUI 里移动/旋转箭头工具（transform gizmo）的可视化实体。
- **触发**：在窗口里拖动模型、或用变换 gizmo 时刷出。
- **原因**：GUI 侧的 gizmo 可视化实体 / Fuel 模型实例尝试同步位姿，但 server 的 world 里没有对应实体（entity id 解析为 0）。
- **结论**：Gazebo Harmonic 的已知噪音，不影响仿真、渲染、建图、导航。

---

## 四、建图与导航阶段

### 8. Nav2 导航节点未激活（发目标点不规划路径）

- **现象**：`navigation2.launch.py` 启动后 RViz 能显示地图，但发 2D Goal Pose 后机器人不动、不出现绿色规划路径。
- **原因**：Nav2 部分核心节点（`planner_server` / `bt_navigator` / `behavior_server` / `velocity_smoother` 等）启动后卡在 `inactive` 状态，lifecycle_manager 没把它们激活。
- **排查**：`ros2 lifecycle get /planner_server` 显示 `inactive [2]`（正常应是 `active [3]`）。
- **解决**：手动激活所有 inactive 节点后重新发 goal：
  ```bash
  ros2 lifecycle set /planner_server activate
  ros2 lifecycle set /bt_navigator activate
  ros2 lifecycle set /behavior_server activate
  ros2 lifecycle set /velocity_smoother activate
  # 其余同理：smoother_server / waypoint_follower / collision_monitor
  ```

  > 注：这个现象不是每次都会出现——有时 lifecycle_manager 能正常自动激活全部节点。只有发现「发 goal 不规划路径」时，才需要按上面手动激活。

### 9. 建图 odom 漂移（地图膨胀 / 出现重影）

- **现象**：slam_toolbox 建出的图比实际场地大好几倍，地图里出现重复的、不完整的「重影」，未知区占比高。
- **原因**：遥控时撞墙 / 轮子打滑 → 轮子编码器 odom 累计误差 → 机器人「以为」的位置和实际不符 → 回环对不上 → 同一片区域被重复建图。
- **预防**：极慢速遥控、绝不撞墙、走走停停、绕场一圈回环闭合。
- **后果**：带重影的地图导航定位会乱，不能直接用；可先用官方标准地图（`turtlebot3_navigation2/map/`）跑通导航流程。

### 10. teleop 键盘被输入法拦截（按键无反应 / 回显到终端）

- **现象**：`teleop_keyboard` 打印了 `Control Your TurtleBot3!` 但按键没反应、字符直接回显到终端。
- **原因**：ibus 中文输入法在 X 层拦截按键，teleop 读不到 stdin。
- **解决**：`Super+Space` 切英文输入源，或 `ibus exit` 临时退出输入法。

### 11. teleop 消息类型不匹配（`teleop_twist_keyboard` 遥控不动）

- **现象**：用通用 `teleop_twist_keyboard` 遥控，车不动。
- **原因**：TurtleBot3 Jazzy 的 cmd_vel bridge 要 `TwistStamped`，而 `teleop_twist_keyboard` 发的是 `Twist`。
- **解决**：改用 TurtleBot3 自带的 `ros2 run turtlebot3_teleop teleop_keyboard`（Jazzy 下自动发 TwistStamped）。

---

## 五、`~/.bashrc` 最终配置

```bash
source /opt/ros/jazzy/setup.bash

# TurtleBot3 仿真环境
export TURTLEBOT3_MODEL=burger
source ~/turtlebot3_ws/install/setup.bash
export GZ_IP=127.0.0.1
```

> 改完 `.bashrc` 后**新开终端**才生效，旧窗口不会重载。
