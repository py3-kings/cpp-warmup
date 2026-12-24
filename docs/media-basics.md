# W4-C++-1：区分编码和封装

## 1. 实验目标

区分容器、编码、压缩数据和解码后数据的职责。

本次实验验证：

- MP4 容器负责组织媒体轨道和时间信息。
- H.264、MPEG-4 Part 2 是视频编码。
- AAC 是音频编码。
- YUV 是解码后的视频像素数据表示。
- PCM 是解码后的音频采样数据表示。

环境：WSL Ubuntu、FFmpeg 6.1.1、ffprobe 6.1.1、C++17 工程。

## 2. 输入与实验文件

正常样例：
- data/w4-h264-aac.mp4
- 640x360
- 30 FPS
- 48000 Hz
- 单声道
- 时长 10 秒

编码对照：
- data/w4-mpeg4-aac.mp4

边界样例：
- data/w4-audio-only.m4a
- 只有 AAC 音频流

## 3. 容器与编码分析

### 3.1 H.264 + AAC

ffprobe 实际结果：

format_name=mov,mp4,m4a,3gp,3g2,mj2
duration=10.000000
size=1091037
bit_rate=872829

视频流：
- codec_type=video
- codec_name=h264
- width=640
- height=360
- pix_fmt=yuv420p
- avg_frame_rate=30/1
- nb_frames=300

音频流：
- codec_type=audio
- codec_name=aac
- profile=LC
- sample_rate=48000
- channels=1

结论：MP4 容器包含 H.264 视频流和 AAC 音频流。

### 3.2 MPEG-4 Part 2 + AAC

实际结果：

视频：
- codec_name=mpeg4
- codec_type=video
- width=640
- height=360

音频：
- codec_name=aac
- codec_type=audio
- sample_rate=48000
- channels=1

容器：
- format_name=mov,mp4,m4a,3gp,3g2,mj2
- duration=10 秒

结论：相同 MP4 容器可以包含不同视频编码。
不能通过 .mp4 后缀推断视频编码。

### 3.3 仅音频边界实验

实际结果：

- format_name=mov,mp4,m4a,3gp,3g2,mj2
- nb_streams=1
- codec_type=audio
- codec_name=aac
- sample_rate=48000
- channels=1

结论：没有视频流不影响容器与编码的区分。

## 4. 解封装与解码链路

视频：

MP4 -> H.264 Packet -> H.264 Decoder -> YUV Frame

音频：

MP4 -> AAC Packet -> AAC Decoder -> PCM Samples

解封装负责从容器中提取压缩媒体 Packet。
解码负责将压缩 Packet 转换为可处理的媒体数据。

解码输出格式还受到解码器及输出配置影响。
例如本次视频输出使用 YUV420P，音频输出使用 PCM S16LE。

## 5. 未压缩数据量计算

### 5.1 YUV420P

每个像素平均占用 1.5 bytes。

640 * 360 * 1.5 = 345600 bytes/frame

345600 * 30 = 10368000 bytes/second

10368000 * 10 = 103680000 bytes

理论大小：103.68 MB。

实际提取：
103680000 bytes。

视频帧数：
300。

结果：PASS。

### 5.2 PCM S16LE

单声道、48000 Hz、16 bit：

48000 * 1 * 16 / 8 = 96000 bytes/second

96000 * 10 = 960000 bytes

理论大小：960000 bytes，即 0.96 MB。

实际原始提取：
960512 bytes。

定长 10 秒提取：
960000 bytes。

## 6. AAC 时间边界分析

首个 AAC Packet：

pts=-1024
dts=-1024
duration=1024
skip_samples=1024

常规 AAC Packet 持续时间：

1024 / 48000 = 0.021333 秒。

最后一个 Packet：

pts=479232
duration=768

PCM 实际大小比理论值多：

960512 - 960000 = 512 bytes

512 / 2 = 256 samples。

定长 10 秒提取后：

960000 bytes。

结论：实际输出存在 AAC 帧边界与时间裁剪差异。
首包跳过信息和尾包持续时间提供了边界证据。
不能将原始 PCM 大小直接等同于理论 10 秒大小。

## 7. 独立变式

问题：为什么同一个 MP4 容器可以包含不同编码？

预测：
MP4 定义容器组织方式，编码由各媒体轨道选择。
因此同一个容器格式可以封装不同视频编码和音频编码。

实际结果：
H.264 + AAC 和 MPEG-4 Part 2 + AAC 两个样例均被识别为 MP4 格式族。
视频 codec_name 分别为 h264 和 mpeg4。

预测与实际一致。

## 8. 边界不变量

即使 MP4 只有音频流：

- format 仍然描述容器。
- streams 仍然描述实际媒体流。
- codec_type 识别流类型。
- codec_name 识别编码。
- 不假定第一个流一定是视频。
- 不假定容器必须同时有音频和视频。

## 9. 理解检查

问题一：YUV 和 H.264、PCM 和 AAC 分别位于链路哪一端？

回答：
解码器输出 = 编码器输入域的原始表示。
视频的原始域是 YUV 帧，音频的原始域是 PCM 样本。
这是由各自标准定义的未压缩基带格式决定的，不是容器决定的。

补充：
具体像素格式和 PCM 采样格式还受解码器及输出配置影响。

问题二：只有 AAC 音频流的 MP4 是否仍然遵循容器与编码的区分原则？

回答：
容器与编码的区分原则依然成立。
MP4 无视频流时，它仍是容器，AAC 仍是编码；
容器负责封装、编码负责压缩与还原原始信号（音频 -> PCM）的分工不变，
只是该容器实例不含视频轨而已。

结果：PASS。

## 10. 最终结论

本次实验完成容器、编码、Packet、Frame、YUV 和 PCM 的角色区分。

验证了同一 MP4 容器可以包含不同视频编码；
验证了只有音频流的容器仍然遵循相同的分层原则；
通过实际解码提取验证了 YUV 和 PCM 的数据形式。

## 11. 证据文件

媒体样例：
- data/w4-h264-aac.mp4
- data/w4-mpeg4-aac.mp4
- data/w4-audio-only.m4a

JSON：
- artifacts/w4-h264-aac-probe.json
- artifacts/w4-mpeg4-aac-probe.json
- artifacts/w4-audio-only-probe.json

解码输出：
- artifacts/w4-video.yuv
- artifacts/w4-audio.pcm
- artifacts/w4-audio-10s.pcm

说明：
上述文件路径记录实际实验产物。
原始终端记录需要以实际保存的日志为准，不将报告中的文字描述冒充终端日志。

## 12. TODO

- [x] FFmpeg 环境确认
- [x] H.264 + AAC 样例
- [x] MPEG-4 Part 2 对照
- [x] 仅音频边界实验
- [x] ffprobe JSON 分析
- [x] YUV 提取
- [x] PCM 提取
- [x] 未压缩数据量计算
- [x] AAC 时间边界分析
- [x] 独立变式
- [x] 理解检查
- [ ] 将文档和证据新增到发布仓库
- [ ] GitHub 提交
