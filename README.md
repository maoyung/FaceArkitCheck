# FaceCap ARKit 52 Inspector

獨立開發版，基準為 1.1.0，Windows x64、UE 5.6.1。使用者安裝包在 dist，操作見 [使用說明](docs/blendshape-inspector-zh-TW.md)。

## 從原始碼建置

在本目錄開啟 PowerShell。需要 UE 5.6.1 與相容的 Visual Studio C++ 工具。建置輸出目錄僅供 UAT 使用，每次建置可能清空。

    $name = 'FaceCapBlendshapeInspector'
    & 'C:\Program Files\Epic Games\UE_5.6\Engine\Build\BatchFiles\RunUAT.bat' BuildPlugin "-Plugin=$PWD\unreal\$name\$name.uplugin" "-Package=$PWD\.build\Compiled\$name" -TargetPlatforms=Win64

建置成功後，關閉測試專案，將下列路徑換成測試專案的 Plugins 目錄。開發安裝會覆寫同名檔案，請先備份。

    $env:UE_PROJECT_PLUGINS = 'D:\MyTestProject\Plugins'
    .\tools\blendshape_inspector\install.ps1 -ProjectPlugins $env:UE_PROJECT_PLUGINS

啟動測試專案後從 Tools 開啟面板。自動驗證另需 UE Python、MCP Bridge 5601 和原比較場景，請先確認連到指定專案，再於同一 PowerShell 執行。

    python tools/blendshape_inspector/verify_in_ue.py
    python tools/blendshape_inspector/verify_dock_live.py

## 發行

將 packaging 內兩個檔案放到發行目錄根層，再把編譯好的外掛放到同層 Plugins/FaceCapBlendshapeInspector，壓縮這些內容。dist 保留原始發行包。docs 內舊測試紀錄僅供參考。
