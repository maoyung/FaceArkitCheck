FaceCap ARKit 52 表情檢視器 1.1.0　｜　Windows x64 · UE 5.6.1 · Build ID 43139311

安裝
1. 關閉目標專案，將 ZIP 全部解壓縮。
2. 雙擊 Install.cmd 選取專案的 .uproject，也可以將 .uproject 拖到 Install.cmd。
   不會覆蓋既有外掛。手動安裝可把 Plugins 裡的 FaceCapBlendshapeInspector 資料夾複製到專案的 Plugins 下。
3. 開啟專案，在主選單 Tools 搜尋 FaceCap，點「FaceCap ARKit 52 表情檢視」。
   若找不到，請在 Edit → Plugins 確認 Live Link 和 FaceCap ARKit 52 Inspector 都已啟用，再重啟。

第一次測試
角色的動畫藍圖需要 Live Link Pose 節點及對應的 ARKit 曲線映射。空白場景可開面板，清單會是空的。
把「原始臉部 Subject」由 cam02 改成角色節點使用的名稱，按「自動加入場景角色」，只勾選要測試的角色。
選 18 JawOpen，權重拉到 1，按「套用／切換」。Live Mode 可即時拖動，混合模式可疊加表情。
完成後按「停止測試／恢復 Live Link」。全部清零只會顯示中性表情。
這是編輯器工具，未附角色、場景、鏡頭工具或手機接收器。

更新與移除
關閉 UE，將舊的 Plugins/FaceCapBlendshapeInspector 整個移到專案外備份，再安裝新版。
若專案明確啟用了此外掛，移除前請先在 Plugins 停用。其他引擎版本或 Build ID 不符時，請用附帶的 Source 及 .uplugin 重新編譯。
