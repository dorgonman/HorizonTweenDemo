# Win64 binary distribution for the 5.9.1 Demo. Update this pin with the release.
[CmdletBinding(DefaultParameterSetName = 'Feed')]
param(
    [Parameter(ParameterSetName = 'Offline', Mandatory)][string]$Package,
    [Parameter(ParameterSetName = 'Feed')][string]$Source = 'nuget.org'
)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$version = '5.9.1.457'
$digest = '0EA3D79BE4125133EF40C2C1A75D63FE9B40E9E7B27DF0B5B959BCD98ABDF1F1'
$name = "HorizonTweenDemo.$version"
$plugin = 'Plugins/HorizonTweenPlugin'
$descriptor = Join-Path $PSScriptRoot "$plugin/HorizonTweenPlugin.uplugin"
$project = Get-Content -LiteralPath "$PSScriptRoot/HorizonTweenDemo.uproject" -Raw | ConvertFrom-Json
if ($project.EngineAssociation -ne '5.9') { throw 'This package requires the UE 5.9 Demo.' }
if (Test-Path -LiteralPath $descriptor) {
    $existing = Get-Content -LiteralPath $descriptor -Raw | ConvertFrom-Json
    if ($existing.VersionName -ne '5.9.1' -or $existing.EngineVersion -ne '5.9.0') {
        throw 'Existing plugin differs from the 5.9.1 Demo. Use a clean copy.'
    }
}

if (!$Package) {
    $cache = Join-Path $PSScriptRoot "Intermediate/NuGetCache/$([guid]::NewGuid())"
    [void][IO.Directory]::CreateDirectory($cache)
    if ($Source -eq 'nuget.org') {
        $Package = Join-Path $cache "$name.nupkg"
        $uri = "https://api.nuget.org/v3-flatcontainer/horizontweendemo/$version/horizontweendemo.$version.nupkg"
        [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
        try {
            Invoke-WebRequest -UseBasicParsing -Uri $uri -OutFile $Package -TimeoutSec 90
        } catch {
            throw "Cannot download $name from NuGet.org. Check connectivity or pass -Package with the exact release archive."
        }
    } else {
        if (!(Get-Command nuget.exe -ErrorAction SilentlyContinue)) {
            throw 'A custom feed requires nuget.exe on PATH. Use -Package for offline installation.'
        }
        & nuget.exe install HorizonTweenDemo -Version $version -Source $Source -OutputDirectory $cache -PackageSaveMode nupkg -NonInteractive -DirectDownload -NoCache -Verbosity quiet
        if ($LASTEXITCODE) { throw "Cannot install $name from the selected feed. Check its availability." }
        $Package = Join-Path $cache "$name/$name.nupkg"
    }
}
if (!(Test-Path -LiteralPath $Package -PathType Leaf)) { throw "Missing archive. Supply $name.nupkg." }
Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
$stream = [IO.File]::OpenRead((Get-Item -LiteralPath $Package).FullName)
try {
    $sha = [Security.Cryptography.SHA256]::Create()
    try {
        $actual = [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-', '')
    } finally {
        $sha.Dispose()
    }
    if ($actual -ne $digest) {
        throw "Wrong or corrupt archive. Use the published $name.nupkg."
    }
    $stream.Position = 0
    $zip = [IO.Compression.ZipArchive]::new($stream)
    function Read-PackageJson([string]$Path) {
        $reader = [IO.StreamReader]::new($zip.GetEntry($Path).Open())
        try { $reader.ReadToEnd() | ConvertFrom-Json } finally { $reader.Dispose() }
    }
    $metadata = Read-PackageJson 'Build/Metadata/Win64_Editor.json'
    $target = Read-PackageJson 'Binaries/Win64/HorizonTweenDemoEditor.target'
    if ($metadata.GameVersion -ne $version -or $metadata.Platform -ne 'Win64' -or
        $metadata.ArtifactKind -ne 'Editor' -or $target.TargetName -ne 'HorizonTweenDemoEditor' -or
        $target.Version.BuildId -ne '61469031') { throw 'Unexpected Win64 Editor package metadata.' }

    $files = @('Binaries/Win64/HorizonTweenDemoEditor.target')
    foreach ($module in 'HorizonTweenDemo', 'HorizonTween') {
        $dir = if ($module -eq 'HorizonTween') { "$plugin/Binaries/Win64" } else { 'Binaries/Win64' }
        $manifest = Read-PackageJson "$dir/UnrealEditor.modules"
        $dll = "UnrealEditor-$module.dll"
        if ($manifest.BuildId -ne $target.Version.BuildId -or $manifest.Modules.$module -ne $dll) {
            throw "Incompatible $module binary manifest."
        }
        $files += "$dir/$dll", "$dir/UnrealEditor.modules", "$dir/UnrealEditor.uclasses"
    }
    foreach ($file in $files) {
        if ($zip.GetEntry($file).Length -le 0) { throw "Missing package payload $file." }
    }
    foreach ($file in $files) {
        $out = Join-Path $PSScriptRoot $file
        [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($out))
        [IO.Compression.ZipFileExtensions]::ExtractToFile($zip.GetEntry($file), $out, $true)
    }
    # A source ZIP omits gitlinks. Supply only the binary runtime descriptor in that case.
    if (!(Test-Path -LiteralPath $descriptor)) {
        $binaryPlugin = [ordered]@{
            FileVersion = 3
            Version = 208
            VersionName = '5.9.1'
            EngineVersion = '5.9.0'
            FriendlyName = 'Horizon Tween'
            CanContainContent = $false
            Modules = @(@{ Name = 'HorizonTween'; Type = 'Runtime'; LoadingPhase = 'Default' })
            Plugins = @(@{ Name = 'Paper2D'; Enabled = $true })
        }
        $binaryPlugin | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $descriptor -Encoding ASCII
    }
} finally {
    if ($zip) { $zip.Dispose() }
    $stream.Dispose()
}
Write-Output "Installed $name Win64 Editor for UE 5.9 build $($target.Version.BuildId)."
