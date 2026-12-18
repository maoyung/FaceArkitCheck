# FaceCap ARKit 52 Inspector

## Windows 安裝包

- [UE 5.8.3 · Win64](https://github.com/maoyung/FaceArkitCheck/raw/main/dist/FaceCap-ARKit52-1.1.0-UE5.8.3-Win64.zip)
- [UE 5.6.1 · Win64](https://github.com/maoyung/FaceArkitCheck/raw/main/dist/FaceCap-ARKit52-1.1.0-UE5.6.1-Win64.zip)

關閉目標專案，完整解壓對應版本的 ZIP，雙擊 Install.cmd 選取 .uproject。重新開啟 UE 後從 Tools → FaceCap ARKit 52 表情檢視 進入。若已有同名外掛，請先移到專案外備份。開發專案本身已包含外掛原始碼，請依下方「本機即時測試」操作。

獨立開發版，基準為 1.1.0，Windows x64、UE 5.6.1。使用者安裝包在 dist，操作見 [使用說明](docs/blendshape-inspector-zh-TW.md)。

## 從原始碼建置

在本目錄開啟 PowerShell。需要 UE 5.6.1 與相容的 Visual Studio C++ 工具。建置輸出目錄僅供 UAT 使用，每次建置可能清空。

    $name = 'FaceCapBlendshapeInspector'
    & 'C:\Program Files\Epic Games\UE_5.6\Engine\Build\BatchFiles\RunUAT.bat' BuildPlugin "-Plugin=$PWD\Plugins\$name\$name.uplugin" "-Package=$PWD\.build\Compiled\$name" -TargetPlatforms=Win64

建置成功後，關閉測試專案，將下列路徑換成測試專案的 Plugins 目錄。開發安裝會覆寫同名檔案，請先備份。

    $env:UE_PROJECT_PLUGINS = 'D:\MyTestProject\Plugins'
    .\tools\blendshape_inspector\install.ps1 -ProjectPlugins $env:UE_PROJECT_PLUGINS

啟動測試專案後從 Tools 開啟面板。自動驗證另需 UE Python、MCP Bridge 5601 和原比較場景，請先確認連到指定專案，再於同一 PowerShell 執行。

    python tools/blendshape_inspector/verify_in_ue.py
    python tools/blendshape_inspector/verify_dock_live.py

## 發行

將 packaging 內兩個檔案放到發行目錄根層，再把編譯好的外掛放到同層 Plugins/FaceCapBlendshapeInspector，壓縮這些內容。dist 保留原始發行包。docs 內舊測試紀錄僅供參考。
## 本機即時測試

開啟 FaceArkitCheck.uproject。預設關卡 L_ARKitReferenceTest 會對準參考頭並開啟檢視器。按 Alt+S 進入 Simulate，確認 cam02 和參考頭已勾選，再勾 Live Mode 並拖動 JawOpen。測完先按「停止測試／恢復 Live Link」，再結束模擬。無需手機或 MCP。

新複製的 Git 工作區若沒有編譯檔，從 dist 的 1.1.0 ZIP 只取 Plugins/FaceCapBlendshapeInspector/Binaries 放回同名外掛資料夾。改 C++ 後請重新編譯，勿拿發行 DLL 覆蓋開發版本。

自動驗證可在關閉本專案後於根目錄執行，確認 Saved/Logs 中出現 FACEARKIT_LIVE_PASS。

    & 'C:\Program Files\Epic Games\UE_5.6\Engine\Binaries\Win64\UnrealEditor.exe' "$PWD/FaceArkitCheck.uproject" /Game/FaceCapDiagnostics/L_ARKitReferenceTest -RenderOffscreen -d3d11 -unattended "-ExecutePythonScript=$PWD/tools/test_reference.py"

參考頭源自 TalkingHead 的 MPFB 模型（原專案標示 CC0，https://github.com/met4citizen/TalkingHead#credits ），動畫藍圖沿用專案內由 Epic Face AR Demo 簡化的 Live Link Pose。測試內容僅用於開發，不放進外掛發行包。
