<p align="right"><a href="AI-INTEGRATION.md">English</a> · <strong>简体中文</strong></p>

# GamePulse AI 集成方案

## 目标体验

用户直接对 Passport 说话。AI 理解请求并调用 GamePulse 工具；GamePulse 在设备本地校验并执行操作，然后 AI 根据真实执行结果回复。

ESP32-C3 不运行大语言模型。语音识别和自然语言理解由连接的语音助手服务负责。

## 推荐工具接口

通过所选的 MCP 语音助手运行环境注册以下设备端工具：

| 工具 | 必需参数 | 行为 |
| --- | --- | --- |
| `gamepulse.add_timer` | `game_id`、`label`、`duration_seconds` | 新建并启动计时器，返回稳定 ID。 |
| `gamepulse.update_timer` | `timer_id`、`duration_seconds` | 替换倒计时并重新开始；可选 `game_id`、`label` 用于改名或重新分配。 |
| `gamepulse.pause_timer` | `timer_id` | 暂停运行中的计时器。 |
| `gamepulse.resume_timer` | `timer_id` | 继续已暂停的计时器。 |
| `gamepulse.complete_timer` | `timer_id` | 将 READY 状态的计时器标记为完成。 |
| `gamepulse.delete_timer` | `timer_id` | 删除计时器。 |
| `gamepulse.list_timers` | 无 | 返回所有运行中、暂停、就绪和空闲计时记录。 |

工具接口使用整数秒；经过范围校验后再转换为毫秒。Timer ID 是稳定标识，不是数组位置。

## 自然语言理解规则

- “Torn 的能量 45 分钟后恢复满”表示新增并启动 Torn energy 计时器，时长为 2700 秒。
- “我刚花掉了能量”应使用已配置的 Torn 能量规则，以及可获取的当前资源值。如果缺少必要数值或规则，应简短追问，不能猜测。
- “把 HoboWars 的计时改成 20 分钟”必须识别具体计时器。如果匹配到多个项目，应先询问用户选哪一个。
- “现在有哪些好了？”和“下一项是什么？”应调用 `gamepulse.list_timers`，并根据设备返回状态回答，不能依赖模型记忆。
- 设备工具未返回成功前，不能声称修改成功。
- 用户提到计时器，不代表授权删除或覆盖一个目标不明确的计时器。

## 游戏配置与规则

游戏 ID 使用稳定 slug，例如 `torn`、`hobowars`、`masked-city`、`zed-city`、`cartel-empire`。计时引擎接受新的游戏 ID；应用层负责显示名称、别名、动作预设，以及可选的恢复/冷却规则。

游戏配置应是可编辑、可持久化的数据，而不是编译期枚举。对于资源恢复，配置应保存计算满值所需的恢复速率/公式，以及最大值和当前值假设。如果无法通过官方 API 获取当前状态，也没有用户提供，就必须追问，不能编造。

## 当前实现边界

- 纯逻辑调度器支持 64 个并行计时槽位和任意游戏 ID 字符串。
- 每个计时器都有稳定 ID。
- `gamepulse_command_apply()` 是与传输方式无关的命令入口，支持新增、更新、暂停、继续、完成和删除；`gamepulse_command_list()` 会返回每个计时器的稳定 ID 快照，供 AI 列表工具使用。
- 当前 GamePulse 分支仍基于 ESP-IDF 5.5.3，尚未集成语音助手/MCP 传输。
- FoloToy 的 XiaoZhi Passport 项目文档说明了设备端 MCP 工具注册方式，但当前项目要求 ESP-IDF 6.0.1 或更新版本。因此直接集成该运行环境需要明确决定是否升级 SDK；另一种方式是为当前分支移植并验证兼容的 MCP/语音传输层。

## 安全与可靠性

- 不得在源码中写入 Wi-Fi 密码、API Key 或服务器 Token。
- 即使参数由 LLM 提供，设备端仍必须校验工具参数和 Timer ID。
- 存储和网络操作放在工作任务中，不能放在按键回调或 LVGL 任务中。
- 使用带版本号的数据结构持久化计时器。重启后只能通过可信实时时钟重建已经过去的时间。
- 只有在真实设备上成功演示完整语音命令后，才能宣称语音集成完成。
