# W4-C++-2：理解时间基

## 1. 实验目标

观察 PTS、DTS 和 time_base，掌握时间单位换算。

理解：
- PTS：Presentation Timestamp，呈现时间戳。
- DTS：Decoding Timestamp，解码时间戳。
- time_base：一个时间戳单位对应的实际时间。

换算公式：

seconds = timestamp * time_base

time_base = numerator / denominator

## 2. 实验输入

- data/w4-h264-aac.mp4
- data/w4-mpeg4-aac.mp4

## 3. 基本换算

输入：

PTS = 180000
time_base = 1/90000

手算：

180000 * 1/90000 = 2 seconds

预期：2 秒。

实际结果：等待运行记录。

## 4. 不同时间基对照

实验 A：

PTS = 180000
time_base = 1/90000
结果 = 2 秒

实验 B：

PTS = 2000
time_base = 1/1000
结果 = 2 秒

结论：

不同时间基下，原始 PTS 数值可以不同，
但换算成统一时间单位后可以表示同一时刻。

## 5. 整数换算与精度

不能先执行整数除法：

timestamp / denominator

例如：

1 / 90000

整数除法结果为 0，会丢失时间精度。

本实验先转换为 long double 再执行乘除运算。

涉及 FFmpeg 时间基重采样时，应学习并使用：

av_rescale_q()

它适用于在两个 AVRational 时间基之间进行整数时间戳换算。

## 6. FFprobe Packet 观察

H.264 + AAC：

```bash
ffprobe -v error \
  -select_streams v:0 \
  -show_packets \
  -show_entries packet=stream_index,pts,dts,pts_time,dts_time,duration_time,flags \
  -of json data/w4-h264-aac.mp4
```

MPEG-4 Video + AAC：

```bash
ffprobe -v error \
  -select_streams v:0 \
  -show_packets \
  -show_entries packet=stream_index,pts,dts,pts_time,dts_time,duration_time,flags \
  -of json data/w4-mpeg4-aac.mp4
```

同时观察音频流：

```bash
ffprobe -v error \
  -select_streams a:0 \
  -show_packets \
  -show_entries packet=stream_index,pts,dts,pts_time,dts_time,duration_time,flags \
  -of json data/w4-h264-aac.mp4
```

实际 packet 结果以本机 FFprobe 输出为准。

PTS 和 DTS 相同不代表所有媒体都没有重排序。
不能人为制造 B 帧差异。

## 7. 缺失时间戳

FFmpeg 使用：

AV_NOPTS_VALUE

表示时间戳不可用。

它是特殊的 int64_t 标记值，不是实际媒体时间。

处理规则：

1. 首先判断 timestamp == AV_NOPTS_VALUE。
2. 缺失时记录为无效或未知。
3. 不得直接参与时间换算。
4. 不得把它当成普通的大整数。
5. FFprobe JSON 中可能表现为 N/A 或字段缺失，具体以实际输出为准。

## 8. 负时间戳

负时间戳不一定错误。

它可能表示：
- 相对于媒体时间原点的负偏移。
- 起始时间偏移。
- 解码或呈现时间轴上的早期时间。

本实验：

-90000 * 1/90000 = -1 second

负时间戳必须正常参与换算。

不能将负值与 AV_NOPTS_VALUE 混为一谈。

## 9. 独立变式：48kHz 音频

预测：

48000 samples / 48000 samples per second = 1 second

使用：

timestamp = 48000
time_base = 1/48000

预期结果：1 秒。

实际结果：等待运行记录。

## 10. 理解检查

问题一：为什么不能直接比较两个流的原始 PTS 数值？

回答：

不同流可能使用不同的 time_base。
相同的 PTS 数值在不同时间基下代表不同的实际时间。
因此必须先换算到统一时间单位，再进行比较。

问题二：正常输入替换成边界输入时，哪条不变量必须成立？

回答：

有效时间戳必须按照对应 time_base 正确换算。
无效时间戳不得作为真实时间参与计算。
负时间戳必须保留其时间方向和数值含义。

## 11. 实验验收

基本换算：等待实际运行。

时间基对照：等待实际运行。

音频独立变式：等待实际运行。

负时间戳：等待实际运行。

无效时间基：等待实际运行。

FFprobe PTS/DTS：等待实际运行。

AV_NOPTS_VALUE：原理已记录，实际样本观察待完成。

## 12. 证据文件

- docs/evidence/w04/timebase-run.log
- docs/evidence/w04/w4-h264-video-packets.json
- docs/evidence/w04/w4-mpeg4-video-packets.json
- docs/evidence/w04/w4-h264-audio-packets.json
- docs/evidence/w04/final-results.txt

## 13. 验收结论

最终结论：NOT_RUN

构建结果：NOT_RUN

CTest 结果：NOT_RUN

FFprobe 结果：NOT_RUN

Git 提交：NOT_RUN

## 14. 实际执行结果（2026-12-25）

根据实际终端记录：

- CMake configure：RC=0
- 独立目标构建：RC=0
- 独立程序运行：RC=0
- 单项 CTest：1/1 PASS
- 完整工程构建：RC=0
- 完整 CTest：16/16 PASS

实际换算：
- 180000 / 90000 = 2 秒
- 2000 / 1000 = 2 秒
- 48000 / 48000 = 1 秒
- -90000 / 90000 = -1 秒

无效时间基分母被正确拒绝。

### FFprobe 实际观察

H.264 视频共观察到 300 个 packet。
已展示的 packet 中 PTS 与 DTS 存在差异。

MPEG-4 视频共观察到 300 个 packet。
前十个 packet 的 PTS 与 DTS 相同。

AAC 音频共观察到 470 个 packet。
首个 packet 的 PTS 和 DTS 均为 -1024，
对应时间为 -0.021333 秒。

### 验收限制

本次程序没有直接链接 FFmpeg，
因此没有直接执行 AV_NOPTS_VALUE 判断测试。

FFprobe JSON 缺失字段统计以独立检查输出为准。
不能把没有观察到缺失值解释成 AV_NOPTS_VALUE 已通过运行测试。

ENGINEERING_ACCEPTANCE=PASS_WITH_LIMITATION
