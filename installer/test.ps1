# Tries the installer out on a build machine: puts Pelimanni in, over an older one, while it is in use, and takes it away again.
#   pwsh installer/test.ps1 -Version 0.1.0          (beside Pelimanni-0.1.0-Windows and its installer; as administrator)
# The machine has no FL Studio, so folders that look like one stand in for it. They are made under Program Files and are
# left there: this is for a machine that is thrown away afterwards, not for your own.
param([Parameter(Mandatory)][string]$Version)
$ErrorActionPreference = 'Stop'
if (-not $env:GITHUB_ACTIONS) { throw 'Only for a build machine on GitHub.' }

$installer = (Resolve-Path "Pelimanni-$Version-Windows-Installer.exe").Path
$package = (Resolve-Path "Pelimanni-$Version-Windows").Path
$script:failed = 0
function Check([bool]$ok, [string]$what) { if ($ok) { Write-Host "  [PASS] $what" } else { Write-Host "  [FAIL] $what"; $script:failed++ } }
function Quietly([string]$program, [string[]]$with) { (Start-Process $program (@('/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART') + $with) -PassThru -Wait).ExitCode }
function Same([string]$a, [string]$b) { (Test-Path $a) -and (Get-FileHash $a).Hash -eq (Get-FileHash $b).Hash }

# ---- The stand-ins
$generators = 'Plugins\Fruity\Generators'
$usual = "$env:ProgramFiles\Image-Line"
$new, $old, $listed, $hidden, $gone = "$usual\FL Studio 2026", "$usual\FL Studio 21", 'C:\Music\FL Studio 2025', 'C:\Other\Studio', "$usual\FL Studio 20"
foreach ($folder in $new, $old, $listed, $hidden, $gone) { New-Item -ItemType Directory -Force "$folder\$generators\3x Osc" | Out-Null }
foreach ($folder in $new, $old, $listed, $hidden) { Set-Content "$folder\FL64.exe" 'a stand-in' }        # ($gone was uninstalled and left some folders)
$programs = 'HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall'
New-Item -Force "$programs\FL Studio 2025" | Out-Null                                                      # $listed: only Windows' list of programs knows of it
Set-ItemProperty "$programs\FL Studio 2025" DisplayName 'FL Studio 2025'
Set-ItemProperty "$programs\FL Studio 2025" UninstallString "`"$listed\uninstall.exe`""
# An older version, put in by hand, and a preset of one's own
$vst3 = "$env:CommonProgramFiles\VST3\Pelimanni.vst3"
New-Item -ItemType Directory -Force "$old\$generators\Pelimanni", "$vst3\Contents\x86_64-win", "$env:USERPROFILE\Documents\Pelimanni\Presets" | Out-Null
Set-Content "$old\$generators\Pelimanni\Pelimanni_x64.dll", "$vst3\Contents\x86_64-win\Pelimanni.vst3", "$vst3\Contents\left over.txt", "$env:USERPROFILE\Documents\Pelimanni\Presets\Mine.preset" 'from before'

$home64 = "$env:ProgramFiles\Pelimanni"
$menu = "$env:ProgramData\Microsoft\Windows\Start Menu\Programs\Pelimanni"
$plugin = "$package\FL Studio\Pelimanni\Pelimanni_x64.dll"
function Plugin([string]$studio) { "$studio\$generators\Pelimanni\Pelimanni_x64.dll" }

Write-Host 'Putting it in'
Check ((Quietly $installer '/LOG=install-1.log') -eq 0) 'the installer says that all went well'
foreach ($studio in $new, $old, $listed) { Check (Same (Plugin $studio) $plugin) "the FL Studio plugin is in $studio" }
Check (-not (Test-Path "$gone\$generators\Pelimanni")) 'nothing goes to an FL Studio that has been removed'
Check (-not (Test-Path "$hidden\$generators\Pelimanni")) 'nothing goes to an FL Studio that nobody pointed at'
$bundle = Get-ChildItem -Recurse -File "$package\VST3\Pelimanni.vst3"
Check (@($bundle | Where-Object { -not (Same ($vst3 + $_.FullName.Substring("$package\VST3\Pelimanni.vst3".Length)) $_.FullName) }).Count -eq 0) "the VST3 plugin is where hosts look for it ($(@($bundle).Count) files)"
Check (Same "$home64\Pelimanni.exe" "$package\Standalone\Pelimanni.exe") 'the app is under Program Files'
Check ((Same "$home64\LICENSE.txt" "$package\LICENSE.txt") -and (-not (Test-Path "$package\Pelimanni Users Guide.pdf") -or (Same "$home64\Pelimanni Users Guide.pdf" "$package\Pelimanni Users Guide.pdf"))) 'the licence and the guide are beside it'
Check ((Test-Path "$menu\Pelimanni.lnk") -and (-not (Test-Path "$package\Pelimanni Users Guide.pdf") -or (Test-Path "$menu\Pelimanni user's guide.lnk"))) 'the Start menu has the app and the guide'
$entry = Get-ItemProperty "$programs\Pelimanni_is1"
Check ($entry.DisplayName -eq 'Pelimanni' -and $entry.DisplayVersion -eq $Version) "Windows lists $($entry.DisplayName) $($entry.DisplayVersion) among its programs"

Write-Host 'The app that was put in'
$app = Start-Process "$home64\Pelimanni.exe" -PassThru
for ($i = 0; $i -lt 60 -and -not $app.HasExited -and $app.MainWindowHandle -eq 0; $i++) { Start-Sleep -Milliseconds 500; $app.Refresh() }
Check (-not $app.HasExited -and $app.MainWindowHandle -ne 0) "opens its window ($($app.MainWindowTitle))"
Check ((Quietly $installer '/LOG=install-2.log') -ne 0 -and (Select-String -Quiet 'In use: .*Pelimanni.exe' install-2.log)) 'the installer does not go on while it is open'
if (-not $app.HasExited) { $app.Kill(); $app.WaitForExit() }

Write-Host 'While a program has the plugin loaded'
Add-Type -Namespace Win -Name Kernel -MemberDefinition '[DllImport("kernel32", CharSet = CharSet.Unicode)] public static extern IntPtr LoadLibraryEx(string name, IntPtr file, uint flags); [DllImport("kernel32")] public static extern bool FreeLibrary(IntPtr module);'
$loaded = [Win.Kernel]::LoadLibraryEx((Plugin $new), [IntPtr]::Zero, 1)
Check ($loaded -ne [IntPtr]::Zero) 'it is loaded'
Check ((Quietly $installer '/LOG=install-3.log') -ne 0 -and (Select-String -Quiet 'In use: .*2026.*Pelimanni_x64.dll' install-3.log)) 'the installer does not go on'
Check ((Quietly "$home64\unins000.exe" '/LOG=remove-1.log') -ne 0 -and (Test-Path "$home64\Pelimanni.exe") -and (Test-Path "$menu\Pelimanni.lnk")) 'neither does the uninstaller, and nothing is missing'
[Win.Kernel]::FreeLibrary($loaded) | Out-Null

Write-Host 'Once more, for the FL Studio in another folder'
Check ((Quietly $installer '/COMPONENTS=flother', '/FLStudio=C:\Nowhere') -ne 0) 'a folder without an FL Studio is refused'
Check ((Quietly $installer '/COMPONENTS=flother,vst3', "/FLStudio=$hidden", '/LOG=install-4.log') -eq 0 -and (Same (Plugin $hidden) $plugin)) "the plugin is in $hidden"

Write-Host 'Taking it away'
Check ((Quietly "$home64\unins000.exe" '/LOG=remove-2.log') -eq 0) 'the uninstaller says that all went well'
for ($i = 0; $i -lt 40 -and (Test-Path $home64); $i++) { Start-Sleep -Milliseconds 500 }                  # (its copy in the temporary folder takes the last steps)
$left = @(foreach ($place in "$new\$generators\Pelimanni", "$old\$generators\Pelimanni", "$listed\$generators\Pelimanni", "$hidden\$generators\Pelimanni", $vst3, $home64, $menu, "$programs\Pelimanni_is1") { if (Test-Path $place) { $place } })
Check ($left.Count -eq 0) "nothing of it is left $($left -join ', ')"
Check (@(foreach ($studio in $new, $old, $listed, $hidden) { if ((Test-Path "$studio\FL64.exe") -and (Test-Path "$studio\$generators\3x Osc")) { $studio } }).Count -eq 4) 'the FL Studios are as they were'
Check (Test-Path "$env:USERPROFILE\Documents\Pelimanni\Presets\Mine.preset") "one's own presets are still there"

if ($script:failed) { Write-Host "$script:failed of the checks failed."; Get-Content install-1.log -ErrorAction SilentlyContinue | Select-Object -Last 60; exit 1 }
Write-Host 'The installer does what it should.'
