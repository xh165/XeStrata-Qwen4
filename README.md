<!--
SPDX-FileCopyrightText: 2026 Niko1221 and the Strata contributors
SPDX-FileCopyrightText: 2026 MistVVK and the XeStrata contributors
SPDX-License-Identifier: LGPL-3.0-or-later AND MIT
-->
# XeStrata

**XeStrata 是一个本地 AI 平台**，目标是在一台个人电脑上提供完整的对话与生成体验。它支持聊天、代码代理 API、视觉、图像生成与编辑、SVG 矢量化、视频放大与跟踪、翻译及 LoRA 训练，可使用 Intel Arc、AMD Radeon（RDNA2 或更新架构）和 NVIDIA GPU。

核心模型之一是 1250 亿参数的 [Qwen3.8-Flash-Next](https://huggingface.co/Qwen/Qwen3.8-Flash-Next)。项目也支持 Qwen3.8-27B、Inkling-2-Mini、SenseNova-Loop-9B、ERNIE-5.5 等文本模型，以及 Qwen-Image-2.1、Mage-Flow、HunyuanImage 3.0、P-H3-Image 等图像模型。本文档对应 XeStrata 开发分支；已整合上游 [Strata](https://github.com/Niko1221/Strata) 截至 0.2.23 的改动。

> **Qwen4 开发状态：** 本分支正在开发 Qwen4-35B-A3B 支持。已在一台 Intel Arc Pro B70 上完成部分组件及图像训练路径验证，使用 `free` 构建模式和 SYCL/Level Zero 后端。Qwen4 完整模型推理、MTP、长上下文、其他 GPU 以及其他构建模式均**尚未验证**。本项目保持硬件无关；针对 B70 的处理限定在对应后端。详情见[验证记录](docs/QWEN4_B70.md)。

## 功能

- **一键配置：** 运行 `xestrata --setup`，按提示选择、下载并启动适合本机的文本、图像和翻译模型。也支持不加载语言模型的 `image-only` 模式。
- **统一网页与 API：** 默认通过 `http://127.0.0.1:8095` 提供 Chat、Images、Tools、Video、Translate、Monitor 和 About 页面，以及 OpenAI 兼容 API、Responses API、Anthropic 兼容 API、vLLM-Omni 兼容图像/视频 API 和 DeepL/LibreTranslate 兼容 API。
- **GPU 显存管理：** 单 GPU 模式下，`gpu_policy auto` 根据空闲显存选择保留、缩小、分层流式加载或卸载模型；多 GPU 系统可将图像生成分配给空闲 GPU（见 [MULTIGPU](docs/MULTIGPU.md)）。
- **工具与训练：** 支持 Skills、MCP、SearXNG 网页搜索和浏览器 LoRA 训练（见 [LORA_TRAIN](docs/LORA_TRAIN.md)）。
- **多厂商 GPU：** Intel（XMX / DP4a）、AMD（WMMA / DP4a）和 NVIDIA（Tensor Core / DP4a）使用统一 SYCL 实现。仅自由软件组件的 `xestrata-free` 支持 Intel、AMD 和 CPU，并在 OBS 发布多个 Linux 发行版的软件包。

## 硬件与系统要求

| 项目 | 要求或建议 |
| --- | --- |
| **GPU** | Intel Arc A/B 系列、AMD Radeon RDNA2 或更新架构，或 NVIDIA Pascal 及更新架构。建议至少 12 GB 显存；更少也可能运行。Pascal 没有 Tensor Core，使用较慢路径。 |
| **CPU** | x86-64，支持 AVX2；存在 AVX-512F/BW/VL/VNNI/VBMI 时会自动使用。 |
| **内存** | 通常需要 32–62 GB；Sync-XS 可从 24 GiB 起。最大量化模型可能需要 100 GB 以上，详见[模型目录](docs/MODELS.md)。 |
| **磁盘** | 模型通常需要 60–110 GB，最大约 190 GB；MTP 层还需约 5 GB。建议使用 NVMe SSD。 |
| **系统** | Linux、Windows 10/11 x64。NVIDIA GPU 或其他 Linux 发行版可使用 [Podman](docs/INSTALL.md#podman)、GitHub Releases 或[源码构建](docs/BUILD.md#installing-from-the-source)。 |
| **BIOS** | 独立显卡建议开启 Above 4G Decoding 和 Resizable BAR，并关闭 CSM。 |

**已验证设备及范围：** Intel Arc Pro B70（主要开发设备；Qwen4 组件和图像训练验证）、Arc A380（算术检查）、NVIDIA RTX 4070 / RTX 3070 / RTX 3050 Laptop（Windows）、AMD RX 9060 XT（RDNA4）。B70 上通过限制显存及关闭 XMX 测试了小显存配置。集成 GPU 验证范围为启动和 Prefill。这里的“已验证”只代表括号内所述范围，不代表所有模型、功能或系统组合都已验证。

### AMD GPU

AMD GPU 的稠密 Prefill 矩阵乘法使用 ROCm rocBLAS / hipBLASLt。运行 `xestrata --check` 可查看 GPU 的 `gfx` 目标。

| GPU | gfx | Ubuntu 26.04 | Fedora 44 / 45 与 Windows |
| --- | --- | :-: | :-: |
| RX 6800 / 6900 | `gfx1030` | 支持 | 支持 |
| RX 6700 | `gfx1031` | 不支持 | 支持 |
| Ryzen RDNA2 集成显卡 | `gfx1035`、`gfx1036` | 不支持 | 支持 |
| RX 7900 | `gfx1100` | 支持 | 支持 |
| RX 7800 / 7700 | `gfx1101` | 支持 | 支持 |
| RX 7600 | `gfx1102` | 不支持 | 支持 |
| Ryzen 集成显卡（780M 等） | `gfx1103` | 不支持 | 支持 |
| Ryzen AI 集成显卡 | `gfx1150` | 不支持 | 支持 |
| Ryzen AI Max 集成显卡 | `gfx1151` | 支持 | 支持 |
| RX 9060 | `gfx1200` | 支持 | 支持 |
| RX 9070 | `gfx1201` | 支持 | 支持 |

RX 6700 或 RX 7600 可使用 Fedora 44/45 或 Podman（ROCm 10.1）。RX 6600（`gfx1032`）、RX 6500 / 6400（`gfx1034`）及 `gfx1152` / `gfx1153` 不支持。

## 选择模型

不确定时，可在 `xestrata --setup` 的提示中直接按 Enter。多 GPU 且显存足够时优先提供 SC117 Swift（`IQ3_S`，否则 `IQ3_XXS`）；普通设备按下表选择首个适配模型：

| 优先级 | 模型 | 参数量 | 建议配置 |
| --- | --- | --- | --- |
| 多 GPU 优先 | **SC117 Swift** | 125B MoE | 适用于可容纳模型的双 GPU 或多 GPU 系统，`IQ3_S` 或 `IQ3_XXS` |
| 1 | **Sync**（XS / S / M） | 125B MoE | RAM 从 24 GiB 起；例如 12 GB 显存 + 64 GB RAM 可使用 Sync-M |
| 2 | **Qwen3.8-27B YASAKANI Loop QSA** | 27B 稠密模型 | 12–32 GB 显存、至少 8 GB RAM；支持视觉和 MTP，默认启用 refusal-removal |
| 3 | **SenseNova-Loop-9B（QSA）** | 9B | 支持视觉；20 GB 显卡可使用 Q5_K_M |
| 4 | **Qwen3.5-2B** | 2B 稠密模型 | 小显卡或纯 CPU 设备 |

另支持 Inkling-2-Mini、Usuzumi-Inkling-2-Mini-A2.5B（v2）、ERNIE-5.5、GigaChat 4 37B-A4B、Edge0、Ornith-1.5、llm-jp-4.1、Qwen3.6-35B-A3B、Qwen3.5-9B/0.8B、GLM-5.3-Flash、本地 GGUF（`--gguf`）和 `image-only` 模式。完整目录见 [docs/MODELS.md](docs/MODELS.md)。

Qwen4-35B-A3B Q4_K_M 正在作为本地 GGUF 模型开发，尚未列为通用安装选项；完整推理和 MTP 尚未验证。请查看 [Qwen4 B70 开发状态](docs/QWEN4_B70.md)。

可选图像功能包括 Qwen-Image-2.1、Mage-Flow、MageTrail、HunyuanImage 3.0、MOSS-Image、Anima、P-H3-Image、Nemotron-Labs-Image-30B-A3B 和 Tools 中的 Unlimited-SVG（见 [IMAGE](docs/IMAGE.md)）。翻译模型包括 PLaMo 3 Translate 2B / 0.8B / 8B（见 [TRANSLATE](docs/TRANSLATE.md)）。

## 安装

各发行版的命令、首次配置、后台服务、更新和卸载步骤见 [docs/INSTALL.md](docs/INSTALL.md)。

1. **没有 NVIDIA GPU 的 Linux 设备：** Intel Arc、AMD Radeon RDNA2 或更新架构，以及纯 CPU 系统可从 OBS 安装自由软件包 `xestrata-free`。支持 Ubuntu 24.04 / 26.04 / 26.10、Debian 13、Fedora 44 / 45、openSUSE Leap 16.1 / Slowroll / Tumbleweed 和 Arch Linux。需要图形界面时再安装 `xestrata-gui`。随后运行 `xestrata --setup`（[详细说明](docs/INSTALL.md#1-linux-without-an-nvidia-gpu-obs)）。
2. **使用 NVIDIA GPU 的 Linux 或 OBS 未覆盖的发行版：** 推荐使用 [Podman](docs/INSTALL.md#podman)，也可使用 GitHub Releases 上的 `contrib-llvm` 软件包（Ubuntu 26.04、Fedora 44 / 45；[详细说明](docs/INSTALL.md#2-linux-with-an-nvidia-gpu-or-a-distribution-not-on-obs)）。
3. **Windows 7z 包：** 从 [GitHub Releases](https://github.com/MistVVK/XeStrata/releases) 解压 `XeStrata-<version>-windows-x64.7z`，运行 `xestrata.exe`；也可以在终端运行 `xestrata-cli.exe`（[详细说明](docs/INSTALL.md#3-windows-7z)）。

源码安装和 `./setup.sh` 说明见 [docs/BUILD.md](docs/BUILD.md#installing-from-the-source)。构建模式有 `free` 与 `contrib-llvm`。本分支的 Qwen4 B70 组件验证仅使用 `free` SYCL/Level Zero 构建；Qwen4 在 `contrib-llvm`、NVIDIA/CUDA、AMD/ROCm、Windows 和其他未测试配置上的状态均为**未验证**。

## 使用

- **网页：** 启动后访问 `http://127.0.0.1:8095`，包含 Chat、Images、Tools、Video、Translate、Monitor 和 About 页面。
- **终端聊天：** `xestrata chat`。输入 `/think low` 可设置思考深度，输入 `/image <path>` 可附加图片。
- **兼容 API：** 客户端可连接 `http://127.0.0.1:8095/v1`。支持 `/v1/responses`、`/v1/messages`、`/v1/images/generations`、`/v1/images/vectorize`、`/v1/videos`、`/v2/translate`、`/v1/lora/jobs` 和 `/v1/skills` 等接口。
- **局域网访问：** 使用 `xestrata --host 0.0.0.0 --api-key <secret>` 从手机或其他电脑连接。
- **后台服务：** 使用 `systemctl --user enable --now xestrata`，可在用户登录期间保持最近配置的模型运行。

## 常见问题

- **首次启动时电脑变慢：** XeStrata 会将约 23–50 GB 数据加载到 RAM，并在首次启动时编译 GPU 内核。可先等待 1–3 分钟；仍然卡顿时选择较小量化版本。
- **下载中断：** 再次运行 `xestrata` 可从中断处继续下载。
- **找不到 GPU：** 运行 `xestrata --setup` 检查驱动和 `render` 组权限。NVIDIA GPU 需要 `contrib-llvm` 构建。
- **Ubuntu 26.04，Intel Arc，内核 7.0.0 ABI 40 及更新：** `drm/pagemap` 问题可能影响 SVM。可使用 HWE 内核（`linux-hwe-7.3`）、Fedora 44/45，或 7.0.0-38 及更早版本。容器使用宿主机内核，不能规避此问题。
- **Intel GPU 上的 IGC 2.27–2.30 或旧版 compute-runtime：** 按 `xestrata --setup` 指引使用 Fedora 44/45、Podman 或搭配 Intel graphics PPA 的 HWE 内核。
- **更多帮助：** 参见[故障排查表](docs/DETAILS.md#when-something-goes-wrong)、[图像问题排查](docs/IMAGE.md#when-something-goes-wrong)和 [LLM Agent 诊断指南](docs/DIAGNOSE.md)。

## 工作原理

XeStrata 将 GPU、RAM、CPU 和 SSD 上的存储与计算组合起来，使大型 MoE 模型能在单张消费级显卡上运行：

- **GPU：** 执行 Attention、稠密层和一部分高频专家。
- **RAM / CPU：** 保存其余专家；低频专家由 CPU（AVX2 / AVX-512）计算，或通过 PCIe 流式传输。
- **SSD：** 保存大型 Embedding 表，每个 Token 只读取所需行。
- **推测解码（MTP / DFlash 2 / DSpark）：** 小型 Draft 模型提出多个候选 Token，再由主模型一次验证，输出质量保持一致。
- **共享计算引擎：** 文本引擎（Qwen3.8-Flash-Next 及普通文本模型）与图像 DiT、VAE、放大器共享矩阵乘法、Attention（XeFlash）、Walsh-Hadamard 变换、压缩 KV 和显存预算管理。

更多细节见 [docs/DETAILS.md](docs/DETAILS.md) 和 [docs/XE.md](docs/XE.md)。

## 文档导航

| 分类 | 文档 | 内容 |
| --- | --- | --- |
| 安装与模型 | [INSTALL](docs/INSTALL.md) · [MODELS](docs/MODELS.md) | 安装方法、模型目录 |
| 功能 | [IMAGE](docs/IMAGE.md) · [LORA_TRAIN](docs/LORA_TRAIN.md) · [TRANSLATE](docs/TRANSLATE.md) · [LLAMA_SWAP](docs/LLAMA_SWAP.md) | 图像/视频/SVG、LoRA 训练、翻译、llama-swap |
| 进阶使用 | [MULTIGPU](docs/MULTIGPU.md) · [BATCHING](docs/BATCHING.md) · [KVA](docs/KVA.md) · [DETAILS](docs/DETAILS.md) | 多 GPU、批处理、KVA、API 和故障排查 |
| 构建与内部实现 | [BUILD](docs/BUILD.md) · [DEVTOOLS](docs/DEVTOOLS.md) · [BENCH](docs/BENCH.md) · [DIAGNOSE](docs/DIAGNOSE.md) · [XE](docs/XE.md) · [QWEN4_B70](docs/QWEN4_B70.md) | 源码构建、开发工具、基准测试、诊断、SYCL 引擎、Qwen4 状态 |
| 贡献 | [CONTRIBUTING](CONTRIBUTING.md) · [AGENTS](AGENTS.md) | 问题与性能报告、PR 要求、代码规范 |

## 许可证与致谢

XeStrata 是自由软件。MistVVK 和 XeStrata 贡献者编写的代码以及 XeStrata 组合项目，按 [GNU LGPL v3 或更新版本](COPYING.LESSER) 分发（详见 `COPYING.LESSER` 和 `COPYING`）。来自上游 [Strata](https://github.com/Niko1221/Strata) 及 ggml / llama.cpp 的代码使用 MIT 许可证；`third_party/` 中的组件遵循各自许可证（见 [third_party/main/README.md](third_party/main/README.md)）。链接 GPU/CPU 厂商数学库和操作系统运行时的 GPL v3 第 7 节附加许可见 [NOTICE](NOTICE)。模型权重遵循各自许可证（见[致谢与许可证](docs/DETAILS.md#credits-and-licenses)）。
