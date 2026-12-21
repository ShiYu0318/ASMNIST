# ASMNIST 操作手冊

> ASMNIST：基於 x86 組合語言之可自訂架構卷積神經網路訓練與視覺化實驗分析系統——以 MNIST 手寫數字及序列辨識為例
>
> ASMNIST: A Configurable Convolutional Neural Network Training and Visual Analytics System in x86 Assembly — An Application to MNIST Handwritten Digit and Sequence Recognition

本手冊說明 Windows 版的安裝、六個分頁的操作、模型編輯、命令列與重現步驟。實驗數據與方法範圍見 [Analysis.md](Analysis.md)，英文快速入門見專案根目錄的 [README](../README.md)。

## 安裝與啟動

從 GitHub Releases 下載 `ASMNIST-*-Windows-x86.zip`，完整解壓縮至可寫入的資料夾，保留 `models/`、`data/`、`ASMNIST.exe` 的相對位置，再雙擊 `ASMNIST.exe`。需要支援 32 位元 x86 程式與 SSE2 的 Windows，可離線執行。自行建置見 README 的 Build from source。

## 導覽與鍵盤

啟動時優先讀取 models/custom.bin，沒有自訂存檔時載入 models/study.bin。Monitor 與 Lab 共用同一套模型參數、手寫輸入與輪次。Analysis 專門讀取已儲存的實驗紀錄。

| 快捷鍵 | 分頁 | 建議操作 |
|---|---|---|
| Ctrl+1 | Dataset | 在 Train 60,000 與 Test 10,000 間切換。每欄標題顯示數字和該類總量。點標題重抽該欄，R 或 Shuffle all 重抽全部。每次每類取九張不同圖片，跨次可重複。選圖後 Monitor 顯示來源、從 0 起算的索引和真實標籤。瀏覽 Test 不會改變訓練資料。 |
| Ctrl+2 | Model | 點右側 Network 選層，左側 Layers 編輯架構，Training 調訓練參數，Regularization 預覽資料增強。按左右箭頭或拖曳刻度調值，Ctrl+Z / Ctrl+Y 復原與重做。 |
| Ctrl+3 | Monitor | 比較同一輸入在不同輪次的預測、卷積核及特徵圖。Train new 會從頭訓練目前架構。 |
| Ctrl+4 | Analysis | 查看已存實驗，包含研究紀錄、個人訓練紀錄、組語移植、算子和量化比較。歷史數字不代表目前草稿的效能。 |
| Ctrl+5 | Monitor → Compare | 逐層查看權重數值、偏置與特徵圖。Input ch 切換卷積輸入通道，Inputs 切換 Dense 權重分頁。Replay 自動回放。 |
| Ctrl+6 | Lab | 針對目前權重試算批次、比較效能、評估混淆矩陣、遮罩及量化。 |
| Ctrl+7 | Sequence | 從左到右書寫 1–6 位，按 R 產生樣本，C 清除（全卷積網路 + CTC），見 [Sequence.md](Sequence.md)。 |

Tab 和 Shift+Tab 依序移動紫色焦點，方向鍵移向鄰近控制項，Enter 或空白鍵啟動。設定值用 Shift+Enter 反向切換。進入畫布後以方向鍵移動游標，按住空白鍵畫線。進入混淆矩陣右側遮罩圖後用方向鍵移動遮罩。Enter 或 Esc 離開操作模式。Seed 輸入框內按 Tab 返回頁面。

Model 設定列可用上下鍵選列、左右鍵調值。滑桿吸附到可用刻度。切換頁面會保留草稿，關閉程式會清除草稿。Discard 放棄修改，Apply model 套用並重新初始化權重，Apply + train 會接著開始訓練。

### Network 操作

- 立體圖每頁顯示最多三個隱藏層。藍色堆疊依序標示卷積與池化後的高、寬、通道數，紅框示意下一個濾波視窗，紫色為全連接層。圖形厚度隨通道數分級變化。以圖下數字為準。Table 切回每頁七層的表格。
- 點選圖層回到 Layers。按住同頁圖層拖到同類型目標，再放開即可排序。Esc 取消拖曳。Tab 進入圖中後，方向鍵選層，Enter 或空白鍵進入第一列設定。Shift 加上下鍵可跨頁移動同類層。Ctrl+Z 和 Ctrl+Y 可復原與重做。
- Training 可調優化器、學習率、排程、批次、輪數、早停、CPU 工作數與 SIMD。Regularization 可調增強、Dense dropout、L2、標籤平滑和梯度裁剪。沒有隱藏全連接層時會停用 dropout。
- 每張圖的理論 MACs 加總每層的輸出位置數 × 每個輸出使用的輸入數 × 輸出通道數，分類層計十類。省略偏置、對齊填充、非線性與池化。FP32 權重容量包含填充，每槽四位元組。

### 從分析圖追到原始數據

Analysis 預設顯示研究模型的逐輪交叉熵、訓練準確率、學習率、累計訓練秒數。圖下比較標準推論、Deskew 和 TTA 的測試結果，三者使用同一組權重。Custom log 可切換到已存的個人紀錄。View data table 可查所有原始列。

Validation ranking 依第二輪驗證準確率排序。同一批 6,000 張訓練與 2,000 張驗證資料共比較 26 組。藍線從 90% 起算，紫線從零起算。點選或用 Tab 選列後按 Enter，可回到反白的原始列。

Lab 使用當前權重。Preview batch 的梯度圖與左側權重格順序一致，藍色為正、紅色為負。Scalar / SSE 以同一行的較長耗時為滿刻度。FP32 / INT8 比較準確率、延遲與模型資料量。完成一次 Evaluate 即可在 Class metrics 查看每類真實樣本數、精確率、召回率與 F1。精確率為命中數除以預測該類的數量，召回率為命中數除以該類真實數量，F1 為兩者的調和平均，分母為零時記零。選一列可跳至最常見的誤判，沒有誤判時顯示正確案例。遮罩旁的十組長條比較原圖與遮罩後的分類機率。


Tiny、Base、Pro 只修改草稿。Load study 載入研究模型，Load custom 載入上次完成的自訂訓練，若有草稿會先詢問。Train new 從頭訓練，可在 Lab 的 Seed 欄位設定種子，預設 318。Pause 保留本次的優化器狀態，Cancel 中止本次訓練，重新載入需按 Load custom 或 Load study。關閉視窗後不支援跨程序續訓。

## Monitor 操作

Monitor 提供總覽、單通道放大和四通道比較。Ctrl+3 開啟總覽，Ctrl+5 或 Compare 可比較四組放大的權重與響應。Ctrl+6 開啟 Lab。切換顯示方式時沿用當前輸入、權重與時間軸。

1. 左鍵點權重或響應圖即可放大該通道。也能用 Tab 或方向鍵選到圖，再按 Enter 或空白鍵。Back 或 Esc 回到上一層，從 Compare 放大時會先回到比較畫面。
2. 放大後點選一格查看數值。鍵盤焦點在網格時可用方向鍵逐格選取，Tab 或 Shift+Tab 移到其他控制項。特徵圖座標是從 0 算起的列、欄。Peak 是此通道響應絕對值的最大值。Next out 在這四個輸出間循環，Out 會切換下一組。
3. 選權重後按 Gradient，或在權重網格按 Enter，會直接進入該參數的梯度實驗。選 Bias 再按 Gradient 可查看偏置。放大時仍可手寫、訓練、切換圖層和回放 Epoch。

左欄可手寫或抽圖。中間每組圖左側是權重，右側是當前輸入的響應。右欄顯示單張圖的預測和十類 Softmax 機率。下方兩張圖顯示訓練交叉熵與訓練準確率。頂部時間是當次推論延遲，效能比較請用 Lab。

- Layer 切換隱藏層，Out 每次切換四個輸出，Input ch 選取卷積輸入通道。全連接層的 Inputs 每次切換 25 個權重。每個權重正值偏藍，負值偏紅。滑鼠移到格子可讀精確數值。左鍵放大，右鍵或 Shift+Enter 直接在 Lab 選取該參數。Lab 的梯度使用原始 FP32 參數。
- 點特徵圖可在 Monitor 原位放大。卷積圖顯示激活與選用的池化之後的值，正值為灰白，負值為紅。Auto scale 對每張卷積圖依自身峰值縮放，Scale 4 固定在絕對值 4 飽和，方便跨輪比較。全連接層長條預設在 1 飽和。Digit 0-9 可切換成依機率排序的 Ranked。
- Standard 切換 Deskew、TTA x3，Fused 切換融合運算，FP32 切換 INT8 預覽。右鍵或 Shift+Enter 反向切換。
- 訓練中最下方顯示進度、學習率、時間與吞吐量。有存檔時可點任一曲線跳到最近的整輪，或按底部輪次與 Replay。00 是初始化。回放與試算保留選定輸入，訓練精度仍為 FP32。

## 自訂模型實驗

選取 Model → Load custom 或 Load study，進 Monitor 選擇輪次，再開 Lab。切換模型、回放或更新權重會使舊測量失效。正在訓練時請先 Pause。現場示範請執行 ASMNIST.exe，[Demo.html](Demo.html) 是可離線瀏覽的截圖導覽，供事前練習。

### 梯度

- Batch gradient → Preview batch 以當前 FP32 權重試算一次模型設定的優化器更新。試算後還原權重、動量、二階矩、學習率、洗牌順序、隨機狀態與批次進度。暫停中可比對下一個實際批次。載入或回放的檔案只有權重及架構，試算時使用重新初始化的優化器，無法重現歷史動量。
- Train new + step 將從頭初始化，執行第一批並暫停。Step batch 在本次訓練繼續一批，Resume 恢復連續訓練。若正在執行驗證，單步會繼續驗證進度。中止後可用 Load custom 或 Load study 還原磁碟上的模型。
- 點 L 選層、Output 選輸出單元，再切換輸入通道或 Dense 的 25 格分頁。可選權重、Bias、PReLU 的 alpha，亦可選最後十類輸出。梯度總和除以實際批次大小為平均梯度。顯示的是裁切和 L2 前的梯度。After 和 Change 為優化器真正計算的值，Adam 或 Momentum 不適用單純的 SGD 公式。

### 效能

Scalar / SSE 用手寫 MASM 的 MULSS、ADDSS 對照 MULPS、ADDPS。只替換前向點積，固定 FP32、標準輸入、分離算子和相同更新狀態。第一層含輸入轉換，完整推論含所有層，兩者各測 64 張圖。訓練為一次相同批次，反傳與優化器皆維持原本 SIMD。五組交錯試驗取中位數，測量後還原訓練狀態。下方檢查第 64 張圖第一層輸出與批次更新後全部權重的最大絕對差。

### 分類與遮罩

Confusion matrix 或 FP32 / INT8 執行 Evaluate，兩者共用一次評估。保持 Monitor 的 Standard、Deskew 或 TTA 和融合設定，對同一組權重跑完測試集 10,000 張。矩陣列是真值，欄是 FP32 預測。點選一個格子後用 Next example 輪流看案例。點右圖抹除中心附近 7 × 7 像素，邊界截斷。Change 是原預測類別機率的百分點變化，Clear mask 可復原，原始資料不會被修改。

INT8 分頁顯示兩種精度的準確率、命中數、暖機後平均延遲、參數資料量與預測不同的張數。以當前模型為準，和 Analysis 的研究歷史紀錄分開。

## 共用命令列

Mac 執行 make train、make test、make analyze。Windows 執行 ASMNIST.exe train、ASMNIST.exe test、ASMNIST.exe analyze。命令列讀取已儲存的 custom.bin，沒有時讀取 study.bin。train 沿用架構與設定從頭訓練，成功後替換 custom.*。test 評估標準 FP32。analyze 量測純量與 SSE、FP32 與 INT8 並列印混淆矩陣。Mac 的視窗正常關閉後才同步存檔，請先關閉再由命令列操作。

## 操作與讀圖

- Monitor 可手寫，也可按 MNIST sample。標準推論可切換 Deskew 和 TTA x3。Deskew 用灰階二階矩求水平斜切量後，以雙線性取樣並做四點抗鋸齒。TTA 平均左移一格、右移一格與原圖的三組機率，顯示中央輸入的特徵圖。
- 開始訓練後，每輪記錄 50 個點。Train CE 是本輪截至該點的平均負對數真實類別機率，Train accuracy 是該輪截至目前的更新前命中率。兩者含當時的增強與 dropout，啟用標籤平滑仍顯示未平滑的 CE。曲線每輪重新累積。每批更新後可在 UI 時間片結束時重畫。
- 00 為初始化權重。訓練完成後點輪數，可以在同一張輸入上比較權重、輸出分布與對應的訓練統計。圖例與色階詳見 Monitor 操作。
- Analysis 的 Study log 保存 26 種設定的兩輪結果和完整重訓歷程。View data table → Final test 跳到測試結果，Custom log 顯示上次自訂訓練。Kernel checks 保存交付時的效能與梯度檢查摘要。表格中的 Slots 含 SIMD 填充，Eval ms 是整份評估資料的時間。
- 預設每輪打散完整 60,000 張。選 Plateau 或 Early stop 時，取最後 5,000 張作驗證，只訓練前 55,000 張。驗證命中數沒有改善時 Plateau 將學習率減半。Early stop 依連續未改善輪數停止。兩者都還原最佳驗證權重。要用全部 60,000 張重訓，請關掉 Early stop 並選其他排程。

## 編輯深度與結構

1. Model → Layers 點右側圖中任一隱藏層，透過 + Conv、+ Dense、Up、Down、Delete 編輯。立體圖每頁三個隱藏層，Table 每頁七層。焦點在圖中時按上下鍵可跨頁選層。左下顯示尺寸變化，右側 Slots 下的線條顯示該層占全部參數槽的比例，含對齊空間。Activation、Init 適用於全部隱藏層。
2. 卷積在前，全連接在後。卷積可選 1、3、5 邊長，步幅 1、不補邊，池化為無、2×2 平均或最大。奇數尾端捨去。插入預設為 8 通道 1×1 卷積或 32 單元全連接。移動限同類區段。輸入灰階 28×28，分類輸出固定十類，補齊十二槽。
3. Invalid 以紅色指出第一個超出空間或記憶體限制的層，修正後才能套用。可用 Ctrl+Z 復原。Training 開啟 Early stop 或選 Plateau 時會保留 5,000 張驗證資料，其餘設定用完整 60,000 張訓練。
4. 層數由工作區容量決定，不受原來兩層卷積、一層隱藏全連接的模板限制。至少一個隱藏層。上限為 16,383 個隱藏描述項、400,000 個參數槽、每層 16,384 個池化前元素、合計 65,536 個元素、非整張輸入的局部卷積視窗最多 512 個元素。最大深度依實際形狀而變，只有部分組合可達描述項上限。編輯器支援 4 到 128 之間的列舉寬度。
5. Monitor 顯示每層四個通道或單元。全連接層畫出各單元前 256 個權重和當下激活值。INT8 時以實際量化係數反量化後著色，特徵圖和機率來自當前推論模式。

## Fused 與 INT8

Monitor 工具列 Fused／Separate 控制接下來的訓練批次及推論。融合模式逐位置完成卷積、偏置、激活及池化歸約。反傳仍保留所需索引與導數，PReLU 也保留激活前數值。沒有池化的層維持一般路徑。

FP32／INT8 按鈕只切換預覽和手寫推論，不改變訓練、選模、驗證或存檔的精度。INT8 每個輸出通道按權重最大絕對值定比例，每層輸入依當張圖動態量化。權重更新、切換階段、重載或改架構會使快取失效。第一次重算時間包含打包，後續命中快取。右下角是單次計時及參數表示所需的位元組，不代表程序記憶體或實際存檔大小。

Analysis → FP32 / INT8 顯示研究模型四條推論路徑的三次中位數。Changed 是與分離 FP32 相比分類結果改變的張數。這是最近執行 compare 的研究紀錄，不代表正在畫布上編輯的自訂模型。

## 共用設定

所有隱藏層共用一種激活函數，PReLU 斜率依通道學習，GELU 採 x·sigmoid(1.702x) 近似。Dropout 只作用於隱藏全連接層。L2 作用於整個參數向量，採耦合式正則化，梯度裁剪是逐元素限制。學習率與批次大小使用列舉值。Rich 疊加仿射、正弦位移、水平筆畫粗細混合與雜訊。

## 程式範圍

Studio 的訓練與推論由手寫 32 位元 MASM 執行。程式入口在 src/asm/main.asm。按 Analysis → MASM comparison 查看交付時的對照。
 
| 模組 | 職責 |
|---|---|
| src/asm/studio32.asm | 動態層配置、He／Xavier 初始化、洗牌、取樣視窗、正反傳迴圈、激活與導數、dropout、損失、批次分派、學習率、TTA 及分類 |
| src/asm/fastmath.asm | SSE2 四路指數近似、ELU、SiLU、GELU 近似及導數 |
| src/asm/fusion.asm | 串流式卷積、激活、池化與首層直接讀取 |
| src/asm/studio_int8.asm | 動態量化、整數乘加、權重讀取 |
| src/ui/model.h、src/ui/editor.h、src/ui/pathview.h | 草稿編輯與實測表格 |
| src/asm/engine.asm | SSE 和 AVX 線性層、池化與反池化、softmax、梯度累加、裁剪、正則化和三種優化器 |
| src/asm/augment.asm | 手寫裁切及置中、仿射與彈性變形、灰階取樣、筆畫增強、Deskew |
| src/asm/controller.asm | 工作執行緒與事件、計時、驗證、早停與回復、梯度檢查、26 組實驗和選模重訓 |
| src/core/network.h | 與 MASM 共用的資料宣告、二進位權重存取、CSV 和終端輸出 |
| src/ui/studio.h、src/gui.c | Win32 操作、繪圖與顯示統計、檔案載入、命令列入口 |

Studio 的 C 端仍負責把使用者設定送給組語、以視窗計時器呼叫批次入口、整理圖表與輸出數據。Lab 用同一個 MASM 模型，C 負責快照、測量及統計。

CPU 自動模式檢查 CPUID、OSXSAVE 與 XCR0。支援 AVX 時，前向每次處理八通道，不足則走四通道 SSE。AVX2 僅偵測。SSSE3 用於符合通道和輸入條件的 INT8 層。個別工作執行緒持有獨立梯度，各批次有固定合併順序。

## 重現

Windows 在可寫入的解壓目錄依序執行 ASMNIST.exe reference、ASMNIST.exe study、ASMNIST.exe compare。Mac 用 make reference、make study、make compare。reference 和 study 各執行 26 組短訓練及一次完整重訓，分別替換 models/reference.* 和 models/study.*。compare 載入 study.bin 並更新 models/paths.csv。

Windows 也可在解壓目錄執行 ASMNIST.exe study、ASMNIST.exe verify、ASMNIST.exe analyze。Mac 在原專案使用 make study、make verify、make analyze、make gui-test。study 重跑選模並覆寫 study.*。verify 測試六種激活的抽樣數值梯度、載入模型後的三種推論、INT8 兩條路徑結果。gui-test 在隔離目錄模擬 Win32 操作，使用交付的資料和模型作回歸測試。Mac 關閉視窗時將自訂模型寫回 models。研究模型與自訂模型使用不同檔名。

方法實作狀態見 [Analysis.md](Analysis.md) 第 6 節。Analysis → MASM comparison 是上次移植的歷史比較，上半部使用三次短訓練中位數，下半部為各版本一次完整訓練的實測時間。

## 資料格式

src/asm/main.asm 引入 32 位元 MASM 核心。src/asm/studio32.asm 實作模型計算與批次更新，src/asm/lab_scalar.asm 提供純量點積。src/gui.c 與各標頭負責 Win32 視窗、調度、資料讀寫、測量與統計。Irvine32 的 WriteString 與 Crlf 用於命令列訓練。MNIST 資料來自 [cvdfoundation/mnist](https://github.com/cvdfoundation/mnist)，可用 `scripts/prepare-data.py` 從原始 IDX 檔轉換。data 中的影像為逐列灰階，每張 784 bytes，標籤每張 1 byte。完整訓練使用 60,000 張，Plateau 或 Early stop 會保留 5,000 張驗證。官方測試集獨立 10,000 張。

## 介面語言

按右上角音效旁的「中文」或「English」，也可以按 `L` 切換語言。用鍵盤時可按 Tab 移到語言按鈕，再按 Enter。切換時會保留模型草稿、訓練進度與手寫輸入。首次使用預設為英文，偏好儲存在 `%LOCALAPPDATA%\ASMNIST.ini`。

若按鈕只顯示 ZH，請安裝微軟正黑體或 Noto Sans CJK TC 後重新啟動。模型代號、技術縮寫、命令列及原始紀錄檔維持原文。

## 音效

點頂端 Sound 或按 M 可在本次執行中切換靜音。程式用 WinMM 播放即時合成的短音。頁面切換、設定、手寫、放大、訓練狀態與無效操作有不同提示。效能量測期間會停音。沒有音訊裝置時仍可操作。
