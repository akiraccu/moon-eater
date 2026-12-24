# Makes the walking, jogging and standing clips from the mannequin animations in your own Unreal Engine.
# It works in a small temporary project, so Moon-Eater itself does not have to be compiled first.
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'find_unreal.ps1')
$work = Join-Path ([IO.Path]::GetTempPath()) ('mooneater_' + [Guid]::NewGuid().ToString('N').Substring(0, 8))
try {
    $unreal = Find-Unreal; $from = Find-Mannequins $unreal
    $anim = Join-Path (Split-Path $PSScriptRoot) 'Duel\Content\Duel\Anim'
    $content = Join-Path $work 'Content\Characters\Mannequins'
    New-Item -ItemType Directory -Force -Path $content | Out-Null
    Copy-Item -Path (Join-Path $from '*') -Destination $content -Recurse
    $project = Join-Path $work 'Clips.uproject'
    '{ "FileVersion": 3, "EngineAssociation": "5.9", "Plugins": [ { "Name": "PythonScriptPlugin", "Enabled": true }, { "Name": "ControlRig", "Enabled": true } ] }' | Set-Content -LiteralPath $project -Encoding Ascii
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'export_walk_clips.py') -Destination $work
    $env:MOONEATER_ANIM = $anim
    $log = Join-Path $work 'log.txt'
    Write-Host 'Making the clips. The first time can take a few minutes...'
    $a = "`"$project`" -run=pythonscript -script=`"$($work.Replace('\','/'))/export_walk_clips.py`" -unattended -nosplash -nullrhi -abslog=`"$log`""
    $p = Start-Process -FilePath (Join-Path $unreal 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe') -ArgumentList $a -Wait -PassThru -WindowStyle Hidden
    $n = @(Get-ChildItem -LiteralPath $anim -File | Where-Object { $_.Name -match '^(walk_|jog_|idle_epic).*\.bin$' }).Count
    if ($n -ne 17) {
        if (Test-Path -LiteralPath $log) { Select-String -LiteralPath $log -Pattern 'LogPython: Error|Fatal error' | Select-Object -First 12 | ForEach-Object { Write-Host $_.Line } }
        throw "Only $n of 17 clips were made (Unreal ended with code $($p.ExitCode))."
    }
    Write-Host 'Done: 17 clips made. You can open Duel\Duel.uproject now.'
} catch { Write-Host $_.Exception.Message -ForegroundColor Red; exit 1 }
finally { if (Test-Path -LiteralPath $work) { Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction SilentlyContinue } }
