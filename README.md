<p align="center">
  <img src="assets/logo/asmnist.svg" alt="ASMNIST" width="360">
</p>

<h1 align="center">A Configurable Convolutional Neural Network Training and Visual Analytics System in x86 Assembly</h1>
<p align="center"><strong>An Application to MNIST Handwritten Digit and Sequence Recognition</strong></p>

<p align="center">
  基於 x86 組合語言之可自訂架構卷積神經網路訓練與視覺化實驗分析系統<br>
  <em>——以 MNIST 手寫數字及序列辨識為例</em>
</p>

<p align="center">
  <a href="https://github.com/ShiYu0318/ASMNIST/releases/latest"><img alt="Release" src="https://img.shields.io/github/v/release/ShiYu0318/ASMNIST?color=75a9f5&label=release&cacheSeconds=3600"></a>
  <img alt="Platform" src="https://img.shields.io/badge/platform-Windows%20x86%20(32--bit)-af93c4">
  <img alt="Language" src="https://img.shields.io/badge/core-x86%20MASM%20%2B%20SSE2-ea7d94">
  <img alt="Test accuracy" src="https://img.shields.io/badge/MNIST%20test-99.34%25-3c8031">
  <a href="LICENSE"><img alt="License" src="https://img.shields.io/badge/license-MIT-lightgrey"></a>
</p>

<p align="center">
  <b>English</b> · <a href="README.zh-TW.md">繁體中文</a>
</p>

![Model editor](docs/figures/editor-en.png)

ASMNIST lets you build a convolutional neural network layer by layer, train it on all 60,000 MNIST images, then draw a digit and replay how every epoch saw it. You can inspect weights and feature maps, check gradients numerically, compare scalar, SIMD, fused and INT8 paths, and trace each test error back to the original image.

The configurable single-digit CNN uses handwritten 32-bit x86 MASM for normalization, forward and backward passes, optimizers, data augmentation, fused operators and INT8 inference. The C host manages Win32, scheduling and files. For Sequence it also synthesizes strips, normalizes strokes and decodes network output.

## Highlights

- **English and Traditional Chinese.** Press `L` or click **中文** / **English** next to Sound. Switch during training without losing progress, edits or handwriting.
- **Layer-level architecture editor.** Insert, delete and reorder convolution and dense layers with 1×1, 3×3 or 5×5 kernels and none, max or mean pooling. Depth is limited only by workspace capacity. Undo and redo are supported, and invalid layers are flagged before you apply.
- **Full training stack in assembly.** Choose among six activations (ReLU, Leaky ReLU, PReLU, ELU, SiLU, GELU), three optimizers (SGD, Momentum, Adam), six learning-rate schedules, Xavier or He initialization, dropout, L2, label smoothing, gradient clipping, early stopping and affine or elastic augmentation.
- **Epoch replay and visualization.** Draw on the canvas and see the softmax output, convolution kernels and activations for each saved epoch. Zoom to any channel and read exact values.
- **Analysis lab.** The lab offers numerical gradient checks, scalar-vs-SSE benchmarks, a confusion matrix with per-class precision, recall and F1, occlusion masks, and a side-by-side FP32 and INT8 comparison.
- **Performance engineering.** Includes SSE2 and SSSE3 kernels, an AVX forward path with automatic fallback, operator fusion of convolution, bias, activation and pooling, 1–4 worker threads with deterministic gradient merge, and per-channel INT8 quantization.
- **Reproducible research.** A 26-configuration pilot sweep with model selection, then a full 8-epoch retrain. Two independent runs produce byte-identical weights.

## Screenshots

| Dataset browser | Epoch replay | Layer comparison |
| :-: | :-: | :-: |
| ![Dataset](docs/figures/dataset.png) | ![Monitor](docs/figures/epoch8.png) | ![Compare](docs/figures/compare.png) |
| **Gradient inspector** | **Error tracing with occlusion mask** | **Validation ranking (26 configs)** |
| ![Gradient](docs/figures/gradient.png) | ![Mask](docs/figures/mask.png) | ![Ranking](docs/figures/ranking.png) |
| **FP32 / INT8 path comparison** | **Training curves** | **Channel zoom** |
| ![Paths](docs/figures/paths.png) | ![Trends](docs/figures/trends.png) | ![Zoom](docs/figures/zoom.png) |

## Quick start (Windows)

1. Download `ASMNIST-v1.2.0-Windows-x86.zip` from [Releases](https://github.com/ShiYu0318/ASMNIST/releases/latest).
2. Extract the entire archive into a writable folder. Keep `ASMNIST.exe` next to `data/` and `models/`.
3. Run `ASMNIST.exe`. It needs Windows with 32-bit x86 support and SSE2 and works offline. The archive includes the MNIST data and a trained model.

| Shortcut | Page | What to try |
| --- | --- | --- |
| `Ctrl+1` | **Dataset** | Switch between Train and Test and press Enter on a digit. Click a column header to resample one class, or press `R` to resample all. |
| `Ctrl+2` | **Model** | Select a layer in *Network* and drag it, or change values with the arrow keys. **Apply model** reinitializes the weights, and **Apply + train** starts a fresh run. |
| `Ctrl+3` | **Monitor** | Clear the canvas, draw a digit, then switch epochs or press Replay. Click a weight or activation to zoom. |
| `Ctrl+4` | **Analysis** | Read the saved study and custom logs. Check whether *Study* or *Custom* is selected. |
| `Ctrl+5` | **Compare** | Compare four channels per layer. Press `Esc` to return. |
| `Ctrl+6` | **Lab** | Preview gradients, benchmark scalar and SIMD paths, and evaluate all 10,000 test digits. Compare FP32 with INT8 and mask parts of misclassified digits. |
| `Ctrl+7` | **Sequence** | Write several digits in one row and read them all at once (CTC). |

`Tab` and `Shift+Tab` move focus, the arrow keys navigate, and Enter activates the focused control. Use the language button beside Sound in the upper right or press `L` to switch between English and Traditional Chinese. The app remembers your choice. `M` toggles sound. See the full [user guide (中文)](docs/Guide.md) for all controls.

## Sequence: multi-digit recognition

The **Sequence** tab (`Ctrl+7`) reads a whole row of up to six handwritten digits at once with a fully convolutional network trained with **CTC loss**, without segmenting the digits first. Convolution, pooling, the CTC forward-backward pass and Adam are hand-written MASM in `src/asm/ctc.asm`; the model is trained on MNIST digits stitched into synthetic strings. Details, results and limitations: [docs/Sequence.md](docs/Sequence.md).

Use **R** for a synthetic example or **C** to clear. Sequence uses its own fixed architecture and weights in models/ctc.bin. On 3,000 synthetic test strings (500 per length) it read **2,887 exactly (96.23%)** with a **1.10% character error rate**. Freehand accuracy has not been measured.

![Sequence](docs/figures/sequence.png)

## Architecture

```mermaid
flowchart LR
    subgraph Host["C host (Win32)"]
        UI["UI pages<br/>src/ui, src/lab"] --> Session["Session and I/O<br/>src/core"]
        Seq["Sequence / src/sequence"]
        CLI["Command line<br/>src/cli.h"] --> Session
    end
    subgraph MASM["Hand-written x86 MASM (src/asm)"]
        CTC["ctc.asm / CNN + CTC + Adam"]
        Studio["studio32.asm<br/>layers, forward/backward, loss"]
        Engine["engine.asm<br/>dense, pooling, softmax, optimizers"]
        Fast["fastmath.asm<br/>SSE2 exp, ELU/SiLU/GELU"]
        Fusion["fusion.asm<br/>fused conv + act + pool"]
        Int8["studio_int8.asm<br/>dynamic INT8 inference"]
        Aug["augment.asm<br/>affine, elastic, deskew"]
        Ctrl["controller.asm<br/>threads, early stop, studies"]
    end
    Seq --> CTC
    Session -- "layer descriptors, batches" --> Ctrl
    Ctrl --> Studio
    Studio --> Engine & Fast & Fusion & Int8 & Aug
```

The default **Pro** model has two 3×3 convolutions (16 and 32 channels) with ReLU and max pooling, a 128-unit dense layer and 10 outputs. It is trained with Adam (lr 0.001, cosine decay), He-uniform initialization, affine augmentation, 10% dropout, L2 1e-4, ±1 element-wise clipping, batch 64, four threads and seed 318.

## Results

All results come from the official 10,000-image MNIST test set. Measurements were taken on Apple M5 through Wine (Windows PE32, SSE2 and SSSE3, no AVX).

| Experiment | Result | Evidence |
| --- | --- | --- |
| Earlier fixed CNN vs Pro FP32 | 96.53% → **99.34%** | [experiments/classic](experiments/classic/), [models/study.csv](models/study.csv) |
| Same Pro weights with deskew | **99.40%**, 60 errors instead of 66 | [models/study.csv](models/study.csv) |
| Separate vs fused FP32 inference | 72.75 → **64.30 µs** per image (−11.6%) | [models/paths.csv](models/paths.csv) |
| INT8 (per-channel weights, dynamic activations) | 99.38%, 90.85 µs, parameters 435,504 → 110,192 bytes (−74.7%) | [models/paths.csv](models/paths.csv) |
| MASM optimization pass (8-epoch full training) | 56.10 s → **42.24 s** (−24.7%), bit-identical weights | [docs/Analysis.md](docs/Analysis.md) |
| Second pool: max vs mean | 97.47% vs 96.88% validation, 3 seeds each | [experiments/ablation/pro.csv](experiments/ablation/pro.csv) |

**Limitations.** The first comparison changes several factors at once. The pooling ablation used 6,000 training images, 2,000 validation images and two epochs, so it doesn't predict full-run gains. Timings depend on the host and translation layer, and INT8 reduced parameter storage but ran slower on this machine. Native Windows, physical AVX hardware and an independent handwriting set haven't been tested. The full write-up is in [docs/Analysis.md](docs/Analysis.md) and the [course report (PDF)](docs/latex/report.pdf).

## Command line

```bat
ASMNIST.exe test        :: evaluate standard FP32
ASMNIST.exe analyze     :: scalar vs SSE, FP32 vs INT8, confusion matrix
ASMNIST.exe train 318   :: retrain the current architecture with seed 318
ASMNIST.exe verify      :: numerical gradients and path consistency checks
ASMNIST.exe reference   :: 26-config pilot study + full retrain (reference.*)
ASMNIST.exe study       :: same sweep, replaces study.*
ASMNIST.exe ctc-check   :: MASM vs C
ASMNIST.exe ctc-test    :: 3,000 synthetic strings
ASMNIST.exe ctc-train 20 318   :: overwrites models/ctc.bin and models/ctc.csv
ASMNIST.exe compare     :: re-measure the four inference paths
```

The app and the first three commands load `models/custom.bin` if it exists and fall back to `models/study.bin`. Training replaces `custom.*`. Run experiments in a scratch copy.

## Build from source

The repository does **not** include the MNIST data, the Irvine32 library or any toolchain.

1. Get an authorized copy of `Irvine32.lib` (see [Kip Irvine's site](https://asmirvine.com/)) and place it in `lib/`.
2. Download the four original MNIST files ([train-images](https://storage.googleapis.com/cvdf-datasets/mnist/train-images-idx3-ubyte.gz), [train-labels](https://storage.googleapis.com/cvdf-datasets/mnist/train-labels-idx1-ubyte.gz), [t10k-images](https://storage.googleapis.com/cvdf-datasets/mnist/t10k-images-idx3-ubyte.gz), [t10k-labels](https://storage.googleapis.com/cvdf-datasets/mnist/t10k-labels-idx1-ubyte.gz)) into one folder.
3. In the **Visual Studio x86 Native Tools Command Prompt**, with *Desktop development with C++*, the Windows SDK and Python 3 installed, run:

```bat
python scripts\prepare-data.py C:\mnist
build.bat
ASMNIST.exe test
```

`prepare-data.py` validates the IDX headers and SHA-256 digests and then writes headerless byte arrays to `data/`.

<details>
<summary>macOS development workflow (Wine + Zig)</summary>

`scripts/run-mac.sh` cross-builds the Windows PE32 binary with `ml.exe` under Wine and Zig as the C compiler. It expects `.tools/ml.exe`, `.tools/ziglang/zig` and a pinned Wine archive `.tools/wine.tar.xz`. These are external prerequisites and are not included.

```sh
make build
make run
make train SEED=318
make test verify analyze
make gui-test                       # isolated Win32 GUI regression tests
bash scripts/ablation.sh > /tmp/pro.csv
make package                        # builds dist/ release archives
```
</details>

## Repository layout

```
ASMNIST/
├── src/
│   ├── asm/            # 32-bit MASM: layers, training, SIMD, fusion, INT8, augmentation
│   ├── core/           # dataset, network spec, options, session state (shared with MASM)
│   ├── ui/             # Win32 pages: dataset, model editor, monitor, trends, audio
│   ├── lab/            # gradient preview, benchmarks, confusion matrix, statistics
│   ├── gui.c           # window and event loop
│   └── cli.h           # command-line dispatch
├── models/             # study weights, replay frames, logs and benchmark tables
├── experiments/        # historical runs, paired timings, ablations, verification logs
├── tests/              # Win32 GUI assertions and capture harness
├── scripts/            # data preparation, build, ablation, GUI tests, packaging
├── docs/
│   ├── Guide.md        # full user guide (中文)
│   ├── Analysis.md     # experiment report, optimization history, method coverage
│   ├── Demo.html       # offline screenshot walkthrough
│   ├── figures/        # screenshots
│   └── latex/          # course report and slides (XeLaTeX sources + PDF)
├── assets/logo/
├── build.bat · Makefile
└── LICENSE · THIRD_PARTY.md
```

## Documentation

- [User guide (中文)](docs/Guide.md) covers every page, shortcut, the model editor, Monitor, Lab and reproduction.
- [Experiment report (中文)](docs/Analysis.md) covers inference paths, full training, the pilot study, the MASM optimization history and method coverage.
- [Course report (PDF)](docs/latex/report.pdf) and [slides (PDF)](docs/latex/slides.pdf).
- [Offline walkthrough](docs/Demo.html). Download the file and open it in a browser.

## Author

Developed by **ShiYu Huang 黃士育 ([@ShiYu0318](https://github.com/ShiYu0318))** as the final project for *Assembly Language and System Programming*, Department of Computer Science and Information Engineering, National Central University (Dec 2026).

## License

The source code is released under the [MIT License](LICENSE). The MNIST dataset, the Irvine32 library and the Microsoft toolchain are **not** covered by this license. See [THIRD_PARTY.md](THIRD_PARTY.md).
