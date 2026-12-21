<p align="center">
  <img src="assets/logo/asmnist.svg" alt="ASMNIST" width="360">
</p>

<h1 align="center">基於 x86 組合語言之可自訂架構卷積神經網路訓練與視覺化實驗分析系統</h1>
<p align="center"><strong>——以 MNIST 手寫數字及序列辨識為例</strong></p>

<p align="center">
  A Configurable Convolutional Neural Network Training and Visual Analytics System in x86 Assembly<br>
  <em>An Application to MNIST Handwritten Digit and Sequence Recognition</em>
</p>

<p align="center">
  <a href="https://github.com/ShiYu0318/ASMNIST/releases/latest"><img alt="Release" src="https://img.shields.io/github/v/release/ShiYu0318/ASMNIST?color=75a9f5&label=release&cacheSeconds=3600"></a>
  <img alt="Platform" src="https://img.shields.io/badge/platform-Windows%20x86%20(32--bit)-af93c4">
  <img alt="Language" src="https://img.shields.io/badge/core-x86%20MASM%20%2B%20SSE2-ea7d94">
  <img alt="Test accuracy" src="https://img.shields.io/badge/MNIST%20test-99.34%25-3c8031">
  <a href="LICENSE"><img alt="License" src="https://img.shields.io/badge/license-MIT-lightgrey"></a>
</p>

<p align="center">
  <a href="README.md">English</a> · <b>繁體中文</b>
</p>

![模型編輯器](docs/figures/editor-zh-TW.png)

ASMNIST 讓你逐層搭建卷積神經網路，用完整 60,000 張 MNIST 訓練，再親手寫一個數字，回放每一輪模型如何看待它。你可以檢視權重與特徵圖、以數值方法驗證梯度、比較純量／SIMD／融合／INT8 運算路徑，並把每個測試錯誤追溯到原始圖片。

單字元 CNN 的核心以手寫 32 位元 x86 MASM 實作，包含像素正規化、前向與反向傳播、優化器、資料增強、算子融合及 INT8 推論。C 負責 Win32 介面、排程、視覺化與檔案讀寫，也為 Sequence 合成字串、正規化軌跡和解碼。

## 特色

- **繁中與英文介面**：按 `L` 或點選右上角音效旁的「中文」或「English」。訓練期間也能切換，保留進度、模型草稿與手寫內容。
- **逐層架構編輯**：插入、刪除、拖曳排序卷積層與全連接層，可選 1×1／3×3／5×5 卷積核與無／Max／Mean 池化。層數只受工作區容量限制，支援復原／重做，套用前會標出無效的層。
- **完整訓練流程皆以組語實作**：6 種激活函數（ReLU、Leaky ReLU、PReLU、ELU、SiLU、GELU）、3 種優化器（SGD、Momentum、Adam）、6 種學習率排程、Xavier／He 初始化，以及 Dropout、L2、標籤平滑、梯度裁剪、早停、仿射與彈性形變增強。
- **逐輪回放與視覺化**：在畫布手寫數字，即時查看 Softmax 機率、卷積核與各層激活，可切換任一已儲存的輪次，並放大單一通道讀取精確數值。
- **分析實驗室**：提供數值梯度檢查、純量與 SSE 效能對照、含每類精確率／召回率／F1 的混淆矩陣、遮罩實驗，以及 FP32 與 INT8 並列比較。
- **效能工程**：SSE2／SSSE3 核心、AVX 前向並自動回退、卷積＋偏置＋激活＋池化的算子融合、1–4 個工作執行緒並以固定順序合併梯度、逐通道 INT8 量化。
- **可重現的研究流程**：26 組先導設定選模後，以完整資料重訓 8 輪。兩次獨立執行得到逐位元組相同的權重。

## 畫面

| 資料集瀏覽 | 逐輪回放 | 逐層比較 |
| :-: | :-: | :-: |
| ![Dataset](docs/figures/dataset.png) | ![Monitor](docs/figures/epoch8.png) | ![Compare](docs/figures/compare.png) |
| **梯度檢視** | **錯誤追溯與遮罩** | **26 組設定驗證排名** |
| ![Gradient](docs/figures/gradient.png) | ![Mask](docs/figures/mask.png) | ![Ranking](docs/figures/ranking.png) |
| **FP32／INT8 路徑比較** | **訓練曲線** | **通道放大** |
| ![Paths](docs/figures/paths.png) | ![Trends](docs/figures/trends.png) | ![Zoom](docs/figures/zoom.png) |

## 快速開始（Windows）

1. 到 [Releases](https://github.com/ShiYu0318/ASMNIST/releases/latest) 下載 `ASMNIST-v1.2.0-Windows-x86.zip`。
2. 完整解壓縮到可寫入的資料夾，保持 `ASMNIST.exe` 與 `data/`、`models/` 位於同一層。
3. 執行 `ASMNIST.exe`。需要支援 32 位元 x86 與 SSE2 的 Windows，可離線使用。壓縮檔已附 MNIST 資料與訓練好的模型。

| 快捷鍵 | 分頁 | 建議操作 |
| --- | --- | --- |
| `Ctrl+1` | **Dataset** | 切換 Train／Test，在數字上按 Enter。點欄標題重抽該類，按 `R` 全部重抽。 |
| `Ctrl+2` | **Model** | 在 *Network* 選層並拖曳，或以方向鍵調整。**Apply model** 會重新初始化權重，**Apply + train** 從頭訓練。 |
| `Ctrl+3` | **Monitor** | 清除畫布後手寫數字，切換輪次或按 Replay。點權重或激活圖可放大。 |
| `Ctrl+4` | **Analysis** | 讀取已儲存的研究與自訂紀錄。注意目前選的是 *Study* 還是 *Custom*。 |
| `Ctrl+5` | **Compare** | 每層並列比較四個通道，按 `Esc` 返回。 |
| `Ctrl+6` | **Lab** | 預覽梯度、比較純量與 SIMD、評估 10,000 張測試圖，比較 FP32 與 INT8，並遮罩誤判圖片的局部。 |
| `Ctrl+7` | **Sequence** | 一次寫一整行數字，由 CTC 模型整串讀出。 |

`Tab`／`Shift+Tab` 移動焦點，方向鍵導覽，Enter 啟動控制項，`M` 切換靜音。按右上角音效旁的「中文」或「English」，也可按 `L` 切換繁體中文與英文。程式會記住上次的語言。完整操作說明見[操作手冊](docs/Guide.md)。

## Sequence：多位數序列辨識

**Sequence** 分頁（`Ctrl+7`）用全卷積網路與 **CTC 損失**一次讀出一整行、最多六位的手寫數字，不需要先把數字切開。卷積、池化、CTC 前向後向與 Adam 都以手寫 MASM 實作於 `src/asm/ctc.asm`，模型以 MNIST 數字拼成的合成字串訓練。架構、結果與限制見 [docs/Sequence.md](docs/Sequence.md)。

按 **R** 產生合成樣本，按 **C** 清空畫布。Sequence 使用獨立固定架構與 models/ctc.bin。以 MNIST 測試集數字合成 3,000 串，每種長度各 500 串。整串答對 **2,887 串（96.23%）**，字元錯誤率 **1.10%**。尚未量測真人手寫準確率。

![Sequence](docs/figures/sequence.png)

## 系統架構

```mermaid
flowchart LR
    subgraph Host["C 主程式（Win32）"]
        UI["介面分頁<br/>src/ui、src/lab"] --> Session["狀態與檔案<br/>src/core"]
        Seq["Sequence / src/sequence"]
        CLI["命令列<br/>src/cli.h"] --> Session
    end
    subgraph MASM["手寫 x86 MASM（src/asm）"]
        CTC["ctc.asm / CNN + CTC + Adam"]
        Studio["studio32.asm<br/>層配置、正反傳、損失"]
        Engine["engine.asm<br/>全連接、池化、softmax、優化器"]
        Fast["fastmath.asm<br/>SSE2 指數、ELU／SiLU／GELU"]
        Fusion["fusion.asm<br/>卷積＋激活＋池化融合"]
        Int8["studio_int8.asm<br/>動態 INT8 推論"]
        Aug["augment.asm<br/>仿射、彈性形變、Deskew"]
        Ctrl["controller.asm<br/>執行緒、早停、選模實驗"]
    end
    Seq --> CTC
    Session -- "層描述、批次" --> Ctrl
    Ctrl --> Studio
    Studio --> Engine & Fast & Fusion & Int8 & Aug
```

預設的 **Pro** 模型包含兩層 3×3 卷積（16、32 通道）接 ReLU 與最大池化、128 個隱藏單元和 10 類輸出。訓練使用 Adam（學習率 0.001，餘弦衰減）、He 均勻初始化、仿射增強、10% Dropout、L2 1e-4、逐元素裁剪 ±1、批次 64、四執行緒，種子為 318。

## 實驗結果

以下結果皆來自官方 10,000 張 MNIST 測試集，在 Apple M5 上透過 Wine 執行量測（Windows PE32，SSE2 與 SSSE3，未使用 AVX）。

| 實驗 | 結果 | 依據 |
| --- | --- | --- |
| 早期固定 CNN 對比 Pro FP32 | 96.53% → **99.34%** | [experiments/classic](experiments/classic/)、[models/study.csv](models/study.csv) |
| 同一組 Pro 權重加 Deskew | **99.40%**，錯誤由 66 張降為 60 張 | [models/study.csv](models/study.csv) |
| 分離與融合 FP32 推論 | 每張 72.75 → **64.30 µs**（−11.6%） | [models/paths.csv](models/paths.csv) |
| INT8（逐通道權重、動態激活） | 99.38%，90.85 µs，參數 435,504 → 110,192 bytes（−74.7%） | [models/paths.csv](models/paths.csv) |
| MASM 優化（完整訓練 8 輪） | 56.10 s → **42.24 s**（−24.7%），權重逐位元相同 | [docs/Analysis.md](docs/Analysis.md) |
| 第二層池化：Max 對比 Mean | 驗證 97.47% 對 96.88%，各 3 個種子 | [experiments/ablation/pro.csv](experiments/ablation/pro.csv) |

**限制**：第一項比較同時改變了多個因素。池化消融只用 6,000 張訓練、2,000 張驗證、兩輪，不能推論完整訓練的差異。計時受主機與轉譯層影響，INT8 雖減少參數儲存，在這台機器上反而較慢。尚未在原生 Windows、實體 AVX 硬體或獨立真人手寫資料集上驗證。完整內容見[實驗報告](docs/Analysis.md)與[期末報告 PDF](docs/latex/report.pdf)。

## 命令列

```bat
ASMNIST.exe test        :: 評估標準 FP32
ASMNIST.exe analyze     :: 純量 vs SSE、FP32 vs INT8、混淆矩陣
ASMNIST.exe train 318   :: 以種子 318 重新訓練目前架構
ASMNIST.exe verify      :: 數值梯度與路徑一致性檢查
ASMNIST.exe reference   :: 26 組先導實驗＋完整重訓（reference.*）
ASMNIST.exe study       :: 同上，覆寫 study.*
ASMNIST.exe ctc-check   :: MASM vs C
ASMNIST.exe ctc-test    :: 3,000 synthetic strings
ASMNIST.exe ctc-train 20 318   :: overwrites models/ctc.bin and models/ctc.csv
ASMNIST.exe compare     :: 重新量測四條推論路徑
```

程式與前三個指令優先讀取 `models/custom.bin`，沒有時改讀 `models/study.bin`。訓練會覆寫 `custom.*`，做實驗前請先複製一份。

## 從原始碼建置

本儲存庫**不包含** MNIST 資料、Irvine32 函式庫或任何編譯工具。

1. 取得授權的 `Irvine32.lib`（見 [Kip Irvine 網站](https://asmirvine.com/)），放進 `lib/`。
2. 下載四個原始 MNIST 檔（[train-images](https://storage.googleapis.com/cvdf-datasets/mnist/train-images-idx3-ubyte.gz)、[train-labels](https://storage.googleapis.com/cvdf-datasets/mnist/train-labels-idx1-ubyte.gz)、[t10k-images](https://storage.googleapis.com/cvdf-datasets/mnist/t10k-images-idx3-ubyte.gz)、[t10k-labels](https://storage.googleapis.com/cvdf-datasets/mnist/t10k-labels-idx1-ubyte.gz)）到同一個資料夾。
3. 在已安裝「使用 C++ 的桌面開發」、Windows SDK 與 Python 3 的 **Visual Studio x86 Native Tools Command Prompt** 執行：

```bat
python scripts\prepare-data.py C:\mnist
build.bat
ASMNIST.exe test
```

`prepare-data.py` 會驗證 IDX 標頭與 SHA-256，再把資料寫成無標頭的位元組陣列存入 `data/`。

<details>
<summary>macOS 開發流程（Wine + Zig）</summary>

`scripts/run-mac.sh` 在 Wine 下以 `ml.exe` 組譯、以 Zig 作為 C 編譯器，交叉建置 Windows PE32 執行檔。需要 `.tools/ml.exe`、`.tools/ziglang/zig` 與固定版本的 Wine 壓縮檔 `.tools/wine.tar.xz`，這些外部工具不隨專案提供。

```sh
make build
make run
make train SEED=318
make test verify analyze
make gui-test                       # 隔離環境的 Win32 介面回歸測試
bash scripts/ablation.sh > /tmp/pro.csv
make package                        # 產生 dist/ 發佈壓縮檔
```
</details>

## 專案結構

```
ASMNIST/
├── src/
│   ├── asm/            # 32 位元 MASM：層運算、訓練、SIMD、融合、INT8、資料增強
│   ├── core/           # 資料集、網路規格、選項、訓練狀態（與 MASM 共用）
│   ├── ui/             # Win32 頁面：資料集、模型編輯、Monitor、曲線、音效
│   ├── lab/            # 梯度試算、效能量測、混淆矩陣、統計
│   ├── gui.c           # 視窗與事件迴圈
│   └── cli.h           # 命令列分派
├── models/             # 研究模型權重、回放、紀錄與效能表格
├── experiments/        # 歷史實驗、成對計時、消融、驗證紀錄
├── tests/              # Win32 介面斷言與截圖工具
├── scripts/            # 資料轉換、建置、消融、介面測試、打包
├── docs/
│   ├── Guide.md        # 完整操作手冊
│   ├── Analysis.md     # 實驗報告、組語優化歷程、方法實作範圍
│   ├── Demo.html       # 可離線瀏覽的截圖導覽
│   ├── figures/        # 截圖
│   └── latex/          # 期末報告與簡報（XeLaTeX 原始碼與 PDF）
├── assets/logo/
├── build.bat · Makefile
└── LICENSE · THIRD_PARTY.md
```

## 文件

- [操作手冊](docs/Guide.md)：涵蓋所有分頁與快捷鍵，以及模型編輯、Monitor、Lab 與重現步驟。
- [實驗報告](docs/Analysis.md)：推論路徑比較、完整訓練、先導實驗、組語移植優化歷程與方法實作範圍。
- [期末報告（PDF）](docs/latex/report.pdf)與[簡報（PDF）](docs/latex/slides.pdf)。
- [離線導覽](docs/Demo.html)：下載後用瀏覽器開啟。

## 作者

**黃士育 ShiYu Huang（[@ShiYu0318](https://github.com/ShiYu0318)）**。國立中央大學資訊工程學系「組合語言與系統程式」期末專題，2026 年 12 月。

## 授權

原始碼以 [MIT License](LICENSE) 釋出。MNIST 資料集、Irvine32 函式庫與 Microsoft 工具鏈**不在**此授權範圍內，詳見 [THIRD_PARTY.md](THIRD_PARTY.md)。
