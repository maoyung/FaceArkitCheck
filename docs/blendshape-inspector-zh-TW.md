# FaceCap ARKit 52 表情檢視器

這是 UE 5.6 編輯器工具，預設不啟用測試，不修改角色資產、Morph Target 或 Android／UVC 流程。

## 開啟與操作

1.1.0 起採用 UE 原生 Nomad 分頁，可拖曳 **FaceCap ARKit 52** 分頁標籤停駐到既有 Layout，也能浮動。面板變窄時按鈕會換行，內容可垂直捲動。配置完成可透過 UE 的 Save Layout 儲存。


在 UE 上方 **Tools → FaceCap ARKit 52 表情檢視** 開啟。也可以在 UE 的 Python 命令執行：

```text
py D:/___/FaceArkitCheck/tools/blendshape_inspector/open_in_ue.py
```

1. 確認「原始臉部 Subject」與角色動畫一致；目前比較場景使用 `cam02`。
2. 在「影響 Actor 清單」確認要檢查的角色。第一次開啟會掃描目前場景；只有勾選的 Actor 會處理。
3. 選擇 52 個 ARKit 係數之一，設定權重 0–1，按「套用／切換」。預設其餘 51 項清零。
4. 「上一項／下一項並套用」可按相同權重逐項比較。「全部清零」顯示中性。
5. 要比較多個 Morph 疊加，勾選「混合模式」後逐項套用；取消混合後下一次套用會清除其他係數。
6. 按「停止測試／恢復 Live Link」，或關閉視窗，恢復原本輸入。

## Live Mode

預設關閉。勾選 **Live Mode** 後，會立即套用目前係數與權重；之後拖動 Slider、修改數值或切換係數都會即時更新清單內角色，不必再按套用。混合模式仍決定是否保留其他係數。

關閉 Live Mode 會停止即時套用，但保留當下測試姿勢；要恢復手機輸入，按「停止測試／恢復 Live Link」。停止測試或關閉分頁會自動關閉 Live Mode，重新開啟仍為停止狀態。

## 影響 Actor 清單

- **自動加入場景角色**：加入目前世界內，具有匹配 Subject 的 Live Link Pose 動畫節點的 Actor。
- **加入 UE 選取 Actor**：先在 Outliner 或視窗選取角色，再按此鈕。
- 每列**勾選／取消勾選**可暫停處理；**移除**會移出清單並立即恢復原節點 Subject。
- **清空清單**會解除所有角色的測試路由。
- **自動加入新角色**可持續掃描；手動移除會關閉自動加入，避免角色立刻被加回。
- 編輯器與 PIE 的同一角色以關卡＋Actor 名稱對應；PIE 結束會切回編輯器實例。清單只保存在當次 UE 工作階段。

清單使用私有測試 Subject，僅暫時切換清單中角色的動畫實例，不停用、不修改手機的 Live Link 來源，清單外的角色維持原輸入。主模型與描邊的 Live Link Pose 節點會一起處理。KiteBoy 經原有 PoseAsset 與重映射；因此最終變形可能不等於裸 Morph 1:1。沒有匹配 Live Link Pose 的 Actor 不會加入；追蹤網格仍顯示相機資料。

## 安裝與來源

來源：`Plugins/FaceCapBlendshapeInspector/`。這個插件只有 Editor 模組，不隨遊戲打包。

```powershell
& D:/___/FaceArkitCheck/tools/blendshape_inspector/install.ps1 -ProjectPlugins $env:UE_PROJECT_PLUGINS
```

安裝到指定專案的 Plugins 目錄。首次安裝的現有 UE 工作階段可用上述 Python 開啟；下次 UE 啟動會自動載入 Tools 選單。工具啟動不會自動套用測試值。停止／關閉會恢復節點 Subject 與編輯器動畫預覽旗標。

## 本機驗證（2026-10-23）

已建置並安裝 UE **5.6.1** Win64 編輯器模組，建置與安裝 DLL 的 SHA-256 一致。工具已在目前 UE 工作階段開啟，測試結束後保持停止狀態。

- 52 項各以權重 0.65 切換，Live Link 評估值正確，其他 51 項為零。
- 混合 jawOpen=0.6、mouthFunnel=0.4 正確；切回單項會清除其他值。
- 場景共掃描到 7 個 Actor：Char09／13／20 原始與修改版，以及 KiteBoy。13 個 SkeletalMesh 元件納入比較；Char20 描邊是跟隨元件，不具獨立曲線評估。
- 各獨立動畫元件的 jawOpen=0.5 驗證通過；KiteBoy 也沿原有動畫流程收到相同曲線。
- 測試中移除 Char09 原始版，確認其節點離開私有測試路由；重新加入後恢復測試路由。
- 清零、拒絕超出範圍的索引／權重，以及停止後來源清單與編輯器預覽旗標恢復檢查通過。

證據：`.build/blendshape-inspector/validation.json`。本次為 UE 編輯器實際來源／動畫實例測試，未進行 PIE 自動化驗收。Windows computer-use 因 sandbox helper 錯誤無法取得面板截圖，因此未聲稱已完成視窗截圖或逐按鈕滑鼠測試。

## 1.1.0 驗證（2026-10-23）

已安裝可停駐的 UE `SDockTab`／Nomad 分頁，固定 Tab ID `FaceCap.ARKit52Inspector`，由全域 Tab Manager 註冊，並更新版本化 DLL 與 UE 模組 manifest。現有 UE 工作階段已關閉舊獨立視窗、開啟新版分頁，無須重啟。

已重新通過 52 項輸入、混合模式、7 個 Actor／13 個元件及 Actor 移除／恢復檢查。新增 7 項驗證：未啟用 Live Mode 時修改權重不開始測試；手動模式保留上次已套用值；Live Mode 啟用立即套用；權重依序 0／0.15／0.4／0.8／1 的同一 Slider 回呼能更新 UE 評估值；切換係數即時清除前項；Live Mode 關閉停止即時套用；關閉分頁恢復路由／預覽旗標且重開保持停止狀態。

證據 `.build/blendshape-inspector/dock-live-validation.json`。這是 UE 實際控制回呼與 Live Link／動畫曲線驗證；未透過滑鼠自動化拖曳分頁或 Slider。配置實際停駐位置由使用者拖曳分頁標籤決定。
