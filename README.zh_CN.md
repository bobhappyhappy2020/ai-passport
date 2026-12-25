# GamePulse

GamePulse 是面向 FoloToy AI Passport 穿戴设备的离线优先多游戏计时器。首页旨在跨游戏显示下一项行动、剩余时间倒计时和快捷计时操作。

## 目标硬件

- ESP32-C3、8 MB Flash、无 PSRAM
- 240 × 320 竖屏
- Standard 与 Motion 两个版本
- UP、DOWN、OK 三按键操作
- 不依赖体感传感器

## 首批游戏配置

- Torn
- HoboWars
- Masked City
- Zed City
- Cartel Empire

没有可用 API 的游戏使用手动计时。Torn API 集成是可选功能，基础使用不依赖它。

## 开发状态

此分支仍在开发中。目前已实现可移植计时状态机和多游戏调度器，并加入主机测试。全新穿戴设备 UI、NVS 持久化和真机验证仍待完成。

详细行为和验收标准请参阅[产品需求](docs/gamepulse/PRD.zh_CN.md)。

## 开发

仓库要求 ESP-IDF 5.5.3。使用以下命令运行主机/静态检查：

```bash
./tools/validate.sh --static
```

固件构建和完整验证需要按文档配置 ESP-IDF 5.5.3：

```bash
./tools/validate.sh --firmware
./tools/validate.sh
```

未确认目标设备并获得对本次固件镜像的明确授权前，不要刷写设备。
