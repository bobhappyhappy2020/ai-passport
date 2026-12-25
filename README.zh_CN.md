# GamePulse

GamePulse 是面向 FoloToy AI Passport 穿戴设备的语音优先多游戏计时助手。目标是让你直接告诉 AI 助手游戏里发生了什么，由 AI 更新计时器；屏幕则负责显示所有游戏中的下一项行动。

## 目标硬件

- ESP32-C3、8 MB Flash、无 PSRAM
- 240 × 320 竖屏
- Standard 与 Motion 两个版本
- UP、DOWN、OK 三按键备用操作
- 不依赖体感传感器

## 游戏与计时器

首批示例包括 Torn、HoboWars、Masked City、Zed City 和 Cartel Empire。计时引擎接受自定义游戏 ID，因此以后增加游戏不需要修改核心计时逻辑。

当前调度器支持 64 个并行计时器，并为每个计时器分配稳定 ID。每个计时器都可以单独设置固定倒计时或资源恢复规则（当前数值、目标数值、每个周期恢复数量和周期时长）。增加新的游戏 ID 不需要修改计时引擎。

## 语音集成状态

目前已实现可移植命令层，可新增、更新、暂停、继续、完成、删除和列出计时器。实际语音助手/MCP 传输层尚未集成。预期语音工作流和当前 SDK 兼容性限制请参阅 [AI 集成方案](docs/gamepulse/AI-INTEGRATION.zh_CN.md)。

## 开发状态

此分支仍在开发中。可移植计时引擎、64 槽位调度器、命令适配层和针对性主机测试已经实现。全新穿戴设备 UI、NVS 持久化、语音传输和真机验证仍待完成。

详细行为和验收标准请参阅[产品需求](docs/gamepulse/PRD.zh_CN.md)。

## 开发

当前分支使用 ESP-IDF 5.5.3。使用以下命令运行主机/静态检查：

```bash
./tools/validate.sh --static
```

固件构建和完整验证需要按文档配置 ESP-IDF 5.5.3：

```bash
./tools/validate.sh --firmware
./tools/validate.sh
```

未确认目标设备并获得对本次固件镜像的明确授权前，不要刷写设备。
