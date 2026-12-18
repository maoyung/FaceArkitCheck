param([Parameter(Mandatory)][string]$ProjectPlugins,[string]$EngineRoot='C:\Program Files\Epic Games\UE_5.6')
$ErrorActionPreference='Stop'
$repoRoot=(Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$sourcePlugin=Join-Path $repoRoot 'Plugins/FaceCapBlendshapeInspector'
$buildPlugin=Join-Path $repoRoot '.build/Compiled/FaceCapBlendshapeInspector'
$destination=Join-Path ([IO.Path]::GetFullPath($ProjectPlugins)) 'FaceCapBlendshapeInspector'
if([IO.Path]::GetFileName($destination) -ne 'FaceCapBlendshapeInspector'){throw 'Unexpected target'}
$descriptor=Get-Content -LiteralPath (Join-Path $sourcePlugin 'FaceCapBlendshapeInspector.uplugin') -Raw | ConvertFrom-Json
$binaryName='UnrealEditor-FaceCapBlendshapeInspector-'+$descriptor.VersionName.Replace('.','_')+'.dll'
$builtDll=Join-Path $buildPlugin 'Binaries/Win64/UnrealEditor-FaceCapBlendshapeInspector.dll'
if(!(Test-Path -LiteralPath $builtDll)){throw 'Build the UE 5.6 editor module first'}
$binaryDir=Join-Path $destination 'Binaries/Win64'
New-Item -ItemType Directory -Force -Path $binaryDir | Out-Null
Copy-Item -LiteralPath (Join-Path $sourcePlugin 'FaceCapBlendshapeInspector.uplugin') -Destination $destination -Force
Copy-Item -LiteralPath (Join-Path $sourcePlugin 'Source') -Destination $destination -Recurse -Force
$installedDll=Join-Path $binaryDir $binaryName
Copy-Item -LiteralPath $builtDll -Destination $installedDll -Force
$engineManifest=Get-Content -LiteralPath (Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor.modules') -Raw | ConvertFrom-Json
@{BuildId=$engineManifest.BuildId;Modules=@{FaceCapBlendshapeInspector=$binaryName}} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $binaryDir 'UnrealEditor.modules') -Encoding utf8
$builtHash=(Get-FileHash -LiteralPath $builtDll -Algorithm SHA256).Hash
$installedHash=(Get-FileHash -LiteralPath $installedDll -Algorithm SHA256).Hash
if($builtHash -ne $installedHash){throw 'DLL hash mismatch'}
Write-Output "Installed: $installedDll"
Write-Output "SHA256: $installedHash"
