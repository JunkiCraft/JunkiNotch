param([switch]$Live,[switch]$Settings,[switch]$MusicRail,[switch]$Motion,[switch]$Clock,[switch]$Focus,[switch]$MaterialPresets,[switch]$RealOptics,[switch]$ClearMotion,[switch]$ClearWorker,[switch]$ClearGpu,[switch]$StreamAdapter,[switch]$ClearVisual,[switch]$WacShader,[switch]$WacBenchmark,[switch]$WacHover,[switch]$DockHover,[switch]$PopupNeutral,[switch]$NativeLens,[switch]$WacMotion,[switch]$WacContent,[switch]$WacRecovery,[switch]$GpuRecovery,[switch]$ClassicWac,[switch]$WacNeutral,[switch]$CompactWac,[switch]$CompactLayout,[switch]$OpticsRecovery,[switch]$OutputGpu,[switch]$AutoRenderer,[switch]$Resources,[switch]$ResourceTelemetry,[string]$WindhawkRoot="C:\Program Files\Windhawk",[string]$EngineVersion="1.7.3")
$ErrorActionPreference="Stop"
$source=Join-Path $PSScriptRoot $(if($Resources){"resources244_fixture.cpp"}elseif($ResourceTelemetry){"resource_telemetry244_fixture.cpp"}elseif($AutoRenderer){"auto_renderer243_fixture.cpp"}elseif($OutputGpu){"output_gpu242_fixture.cpp"}elseif($OpticsRecovery){"optics_recovery240_fixture.cpp"}elseif($CompactLayout){"compact_layout238_fixture.cpp"}elseif($CompactWac){"compact_wac237_fixture.cpp"}elseif($WacNeutral){"wac_neutral236_fixture.cpp"}elseif($ClassicWac){"classic_wac235_fixture.cpp"}elseif($GpuRecovery){"gpu_recovery234_fixture.cpp"}elseif($WacRecovery){"wac_recovery233_fixture.cpp"}elseif($WacContent){"wac_content232_fixture.cpp"}elseif($WacMotion){"wac_motion231_fixture.cpp"}elseif($NativeLens){"native_lens_fixture.cpp"}elseif($PopupNeutral){"popup_neutral_fixture.cpp"}elseif($WacHover){"wac_hover_roi_fixture.cpp"}elseif($DockHover){"stable_hover_fixture.cpp"}elseif($WacShader -or $WacBenchmark){"wac_integrated_fixture.cpp"}elseif($ClearVisual){"clear_visual_fixture.cpp"}elseif($StreamAdapter){"clear_stream_adapter_fixture.cpp"}elseif($ClearGpu){"clear_gpu_fixture.cpp"}elseif($ClearWorker){"clear_worker_fixture.cpp"}elseif($ClearMotion){"clear_motion_fixture.cpp"}elseif($RealOptics){"real_optics_fixture.cpp"}elseif($MaterialPresets){"material_presets_fixture.cpp"}elseif($Focus){"lyrics_focus_fixture.cpp"}elseif($Clock){"clock_fixture.cpp"}elseif($Motion){"lyrics_motion_fixture.cpp"}elseif($MusicRail){"music_rail_fixture.cpp"}elseif($Settings){"lyrics_settings_fixture.cpp"}else{"lyrics_provider_fixture.cpp"})
$clang=Join-Path $WindhawkRoot "Compiler\bin\clang++.exe"
$engine=Join-Path $WindhawkRoot "Engine\$EngineVersion\64"
$workspace=Join-Path ([System.IO.Path]::GetTempPath()) ("junkinotch-lyrics-test-"+[guid]::NewGuid())
New-Item -ItemType Directory -Path $workspace | Out-Null
$exe=Join-Path $workspace "fixture.exe"
$flags=@("-std=c++23",$(if($WacBenchmark){"-O2"}else{"-O0"}),"-static","-static-libstdc++","-static-libgcc","-target","x86_64-w64-mingw32","-DUNICODE","-D_UNICODE","-DWINVER=0x0A00","-D_WIN32_WINNT=0x0A00","-DWH_MOD",'-DWH_MOD_ID=L"junkinotch"','-DWH_MOD_VERSION=L"3.9.0-rc.3-pro.244"',"-mcx16","-Wall","-Wextra","-Werror")
$libs="d2d1 dwrite windowscodecs dwmapi ole32 oleaut32 shell32 shcore uuid runtimeobject wbemuuid dxva2 advapi32 gdi32 user32 powrprof mfplat mfreadwrite mf mfuuid d3d11 dxgi dcomp iphlpapi pdh wtsapi32 winmm shlwapi imm32 crypt32 msimg32 oleacc comctl32 winhttp ntdll psapi xmllite".Split(" ")|ForEach-Object {"-l$_"}
# Reuse response file quoting rather than relying on PowerShell native argument escaping.
$rsp=Join-Path $workspace "test.rsp"
$arguments=@($flags|ForEach-Object {$_ -replace '"','\"'})+@($libs)+@('"'+($engine+"\windhawk.dll").Replace('\','/')+'"','-o','"'+$exe.Replace('\','/')+'"','"'+$source.Replace('\','/')+'"')
[IO.File]::WriteAllText($rsp,($arguments -join [Environment]::NewLine),[Text.UTF8Encoding]::new($false))
& $clang "@$rsp"
if($LASTEXITCODE -ne 0){exit $LASTEXITCODE}
$env:PATH="$engine;$env:PATH"
if($WacBenchmark){$env:JUNKI_WAC_SHADER_BENCH="1"}
Push-Location $workspace
try {
    if($Motion){
        foreach($hz in @(60,120,144)){
            & $exe $hz
            if($LASTEXITCODE -ne 0){exit $LASTEXITCODE}
        }
    }elseif($Live -and -not $Settings -and -not $MusicRail -and -not $Clock -and -not $Focus -and -not $MaterialPresets -and -not $RealOptics -and -not $ClearMotion -and -not $ClearWorker -and -not $ClearGpu -and -not $StreamAdapter -and -not $ClearVisual -and -not $WacShader -and -not $WacBenchmark -and -not $WacHover -and -not $DockHover -and -not $PopupNeutral -and -not $NativeLens -and -not $WacMotion -and -not $WacContent -and -not $WacRecovery -and -not $GpuRecovery -and -not $ClassicWac -and -not $WacNeutral -and -not $CompactWac -and -not $CompactLayout -and -not $OpticsRecovery -and -not $OutputGpu -and -not $AutoRenderer -and -not $Resources -and -not $ResourceTelemetry){
        & $exe --live
    }else{& $exe}
}finally{Pop-Location}
exit $LASTEXITCODE
