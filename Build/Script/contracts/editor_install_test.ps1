# Run on Win64 with Git for Windows and the original NuGet.org release archive.
param(
    [Parameter(Mandatory)][string]$Package,
    [string]$TempRoot = [IO.Path]::GetTempPath()
)
$ErrorActionPreference = 'Stop'
$Package = (Get-Item -LiteralPath $Package).FullName
$root = (Resolve-Path "$PSScriptRoot\..\..\..").Path
$parent = (Resolve-Path -LiteralPath $TempRoot).Path
$work = Join-Path $parent "Tween install $([guid]::NewGuid())"
$bash = Join-Path (Split-Path (Split-Path (Get-Command git.exe).Source)) 'bin\bash.exe'
$entry = 'install_game_package_from_nuget_org'
if (!(Test-Path -LiteralPath $bash)) { throw 'Git for Windows bash.exe is required.' }

function Invoke-FixtureGit {
    & git @args
    if ($LASTEXITCODE) { throw "Fixture Git failed with exit $LASTEXITCODE." }
}
function Assert-Installed([string]$Dir) {
    foreach ($file in 'Binaries/Win64/UnrealEditor-HorizonTweenDemo.dll',
        'Plugins/HorizonTweenPlugin/Binaries/Win64/UnrealEditor-HorizonTween.dll',
        'Plugins/HorizonTweenPlugin/HorizonTweenPlugin.uplugin') {
        if ((Get-Item -LiteralPath "$Dir/$file").Length -le 0) { throw "Missing $file." }
    }
    if ((Test-Path "$Dir/Binaries/Mac") -or (Test-Path "$Dir/unrelated.txt") -or
        (Test-Path "$Dir/HorizonTweenDemo.nuspec")) { throw 'Unrelated payload copied.' }
}
function Assert-Rejected([string]$Dir, [string]$Option, [string]$Value, [string]$Reason) {
    $ErrorActionPreference = 'Continue'
    $output = & "$Dir\$entry.cmd" $Option $Value 2>&1 | Out-String
    $ErrorActionPreference = 'Stop'
    if (!$LASTEXITCODE -or $output -notmatch $Reason -or (Test-Path "$Dir/Binaries") -or
        (Test-Path "$Dir/Plugins")) { throw "Expected failure before installation for $Option. $output" }
}
New-Item -ItemType Directory -Path $work -ErrorAction Stop | Out-Null
Push-Location $work
try {
    $zip = Join-Path $work 'Source ZIP'
    New-Item -ItemType Directory "$zip\.nuget" | Out-Null
    foreach ($file in 'HorizonTweenDemo.uproject', "$entry.cmd", "$entry.ps1", "$entry.sh", '.gitattributes') {
        Copy-Item -LiteralPath "$root\$file" -Destination $zip
    }
    Copy-Item "$root\.nuget\install_game_package*.sh" -Destination "$zip\.nuget"
    $bad = Join-Path $work 'wrong package.nupkg'
    Set-Content -LiteralPath $bad -Value 'invalid'
    Assert-Rejected $zip '-Package' $bad 'Wrong or corrupt'
    Assert-Rejected $zip '-Source' "$work\absent feed" 'selected feed|custom feed'
    Write-Output 'PASS corrupt archive and missing feed return nonzero without installing files'
    foreach ($revision in 99, 100) {
        $decoy = "$zip\Intermediate\NuGetCache\HorizonTweenDemo.5.9.1.$revision"
        New-Item -ItemType Directory -Path $decoy | Out-Null
        Set-Content "$decoy\unrelated.txt" 'retain'
    }
    & "$zip\$entry.cmd" -Package $Package
    if ($LASTEXITCODE) { throw 'ZIP install failed.' }
    Assert-Installed $zip
    foreach ($revision in 99, 100) {
        $decoy = "$zip\Intermediate\NuGetCache\HorizonTweenDemo.5.9.1.$revision"
        if ((Get-Content "$decoy\unrelated.txt") -ne 'retain') { throw 'Cache changed.' }
    }
    Write-Output 'PASS ZIP, spaces, unrelated cwd and mixed .99 / .100 cache'
    Invoke-FixtureGit -C $zip init -q
    Invoke-FixtureGit -C $zip add -- .gitattributes .nuget HorizonTweenDemo.uproject "$entry.cmd" "$entry.ps1" "$entry.sh"
    Invoke-FixtureGit -C $zip -c user.name=Fixture -c user.email=fixture@example.invalid commit -qm fixture
    foreach ($kind in 'tagless', 'tagged') {
        if ($kind -eq 'tagged') { Invoke-FixtureGit -C $zip tag editor/5.9.1.99 }
        $dir = Join-Path $work "$kind clone"
        Invoke-FixtureGit -c core.autocrlf=true clone -q --no-local $zip $dir
        $desc = "$dir\Plugins\HorizonTweenPlugin\HorizonTweenPlugin.uplugin"
        New-Item -ItemType Directory (Split-Path $desc) | Out-Null
        $original = '{"VersionName":"5.9.1","EngineVersion":"5.9.0","FriendlyName":"keep"}'
        Set-Content -LiteralPath $desc -Value $original
        & $bash "$dir\$entry.sh" -Package $Package
        if ($LASTEXITCODE) { throw "$kind Bash wrapper failed." }
        Assert-Installed $dir
        if ((Get-Content -LiteralPath $desc) -ne $original) { throw 'Existing descriptor replaced.' }
        Write-Output "PASS $kind Git Bash clone and descriptor preservation"
    }
} finally {
    Pop-Location
    $resolved = (Resolve-Path -LiteralPath $work).Path
    if ($resolved -ne $work -or (Split-Path $resolved) -ne $parent -or (Get-Item $work).LinkType) {
        throw 'Unexpected test directory. Cleanup refused.'
    }
    Remove-Item -LiteralPath $resolved -Recurse -Force
}
