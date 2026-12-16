param(
    [string]$VersionTag = "v1.0.1",
    [string]$OutDir = ""
)

$ErrorActionPreference = "Stop"

$uwpDir  = Split-Path -Parent $MyInvocation.MyCommand.Path
$xboxDir = Split-Path -Parent $uwpDir
$repoDir = Split-Path -Parent $xboxDir
if ([string]::IsNullOrEmpty($OutDir)) {
    $OutDir = Join-Path $repoDir "dist-msix"
}
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

# Converti tag es. "v1.0.1" -> "1.0.1.0"
$cleanVer = $VersionTag.TrimStart('v', 'V') -replace '[^0-9\.]', ''
$parts = @($cleanVer.Split('.') | Where-Object { $_ -ne '' })
while ($parts.Count -lt 4) { $parts += "0" }
$versionQuad = ($parts[0..3] -join '.')
Write-Host "Building Xbox MSIX version $versionQuad (tag $VersionTag)..."

# 1. Trova Windows 10/11 SDK (fxc.exe, makeappx.exe, signtool.exe)
$kitsBin = "C:\Program Files (x86)\Windows Kits\10\bin"
$sdkDir = Get-ChildItem $kitsBin -Directory |
    Where-Object { $_.Name -match '^10\.0\.\d+\.0$' -and (Test-Path "$($_.FullName)\x64\makeappx.exe") } |
    Sort-Object Name -Descending |
    Select-Object -First 1
if (-not $sdkDir) {
    throw "Windows 10/11 SDK (makeappx.exe) non trovato in $kitsBin"
}
$fxc      = Join-Path $sdkDir.FullName "x64\fxc.exe"
$makeAppx = Join-Path $sdkDir.FullName "x64\makeappx.exe"
$signTool = Join-Path $sdkDir.FullName "x64\signtool.exe"
$cppwinrtInc = "C:\Program Files (x86)\Windows Kits\10\Include\$($sdkDir.Name)\cppwinrt"
$extraInc = ""
if (Test-Path $cppwinrtInc) {
    $extraInc = "/I`"$cppwinrtInc`""
}
Write-Host "Using Windows SDK $($sdkDir.Name)"

# 2. Precompila shader Direct3D 11 (quad.hlsl -> xbox/src/uwp_shaders.inl)
$workDir   = Join-Path $OutDir "work"
$layoutDir = Join-Path $OutDir "layout"
if (Test-Path $workDir) { Remove-Item $workDir -Recurse -Force }
if (Test-Path $layoutDir) { Remove-Item $layoutDir -Recurse -Force }
New-Item -ItemType Directory -Force -Path $workDir, "$layoutDir\Assets" | Out-Null

$hlsl = Join-Path $uwpDir "quad.hlsl"
$vsH  = Join-Path $workDir "vs_quad.h"
$psH  = Join-Path $workDir "ps_quad.h"
& $fxc /nologo /O3 /T vs_4_0 /E VSMain /Fh $vsH /Vn g_vsQuadBytecode $hlsl
if ($LASTEXITCODE -ne 0) { throw "fxc VSMain failed" }
& $fxc /nologo /O3 /T ps_4_0 /E PSMain /Fh $psH /Vn g_psQuadBytecode $hlsl
if ($LASTEXITCODE -ne 0) { throw "fxc PSMain failed" }

$inlPath = Join-Path $xboxDir "src\uwp_shaders.inl"
Set-Content -Path $inlPath -Encoding Ascii -Value ((Get-Content $vsH -Raw) + "`r`n" + (Get-Content $psH -Raw))
Write-Host "Precompiled HLSL shaders -> $inlPath"

# 3. Trova Visual Studio (vcvarsall.bat)
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path $vswhere)) {
    throw "vswhere.exe non trovato"
}
$vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsPath) {
    throw "Installazione Visual Studio C++ non trovata"
}
$vcvarsall = Join-Path $vsPath "VC\Auxiliary\Build\vcvarsall.bat"
Write-Host "Found Visual Studio at: $vsPath"

$srcDir = Join-Path $xboxDir "src"
$cppFiles = @(
    (Join-Path $srcDir "main.cpp"),
    (Join-Path $srcDir "engine2d.cpp"),
    (Join-Path $srcDir "audio.cpp"),
    (Join-Path $srcDir "sprites.cpp"),
    (Join-Path $srcDir "data.cpp"),
    (Join-Path $srcDir "map2d.cpp"),
    (Join-Path $srcDir "game2d.cpp")
) | ForEach-Object { "`"$_`"" }
$cppArgs = $cppFiles -join " "
$exeOut  = Join-Path $layoutDir "LaGugliaXbox.exe"

# Tentativo A: UWP AppContainer statico (/MT + solo windowsapp.lib -> ZERO dipendenze esterne!)
$needVcDepInManifest = $false
$cmdStatic = Join-Path $workDir "compile_static.bat"
$batStaticContent = @"
@echo off
call "$vcvarsall" x64
if errorlevel 1 exit /b 1
cl.exe /nologo /std:c++17 /EHsc /bigobj /O2 /MT /DWINAPI_FAMILY=WINAPI_FAMILY_APP /DXBOX_BACKEND_UWP /DUNICODE /D_UNICODE /DNOMINMAX /I"$srcDir" $extraInc /Fo"$workDir\\" $cppArgs /Fe:"$exeOut" /link /SUBSYSTEM:WINDOWS /APPCONTAINER /MANIFEST:NO /STACK:4194304 /NODEFAULTLIB:kernel32.lib /NODEFAULTLIB:user32.lib /NODEFAULTLIB:gdi32.lib /NODEFAULTLIB:winspool.lib /NODEFAULTLIB:comdlg32.lib /NODEFAULTLIB:advapi32.lib /NODEFAULTLIB:shell32.lib /NODEFAULTLIB:ole32.lib /NODEFAULTLIB:oleaut32.lib /NODEFAULTLIB:uuid.lib windowsapp.lib d3d11.lib dxgi.lib
if errorlevel 1 exit /b 1
dumpbin.exe /headers /imports "$exeOut" > "$workDir\imports.txt"
"@
Set-Content -Path $cmdStatic -Encoding Ascii -Value $batStaticContent
Write-Host "Attempting zero-dependency UWP AppContainer static CRT build..."
& $cmdStatic
$staticOk = ($LASTEXITCODE -eq 0) -and (Test-Path $exeOut)

if ($staticOk) {
    $impText = Get-Content "$workDir\imports.txt" -Raw
    Write-Host "--- Static UWP DLL Imports ---"
    Select-String -Path "$workDir\imports.txt" -Pattern '\.dll' | ForEach-Object { Write-Host $_.Line }
    if ($impText -match '(?i)\b(KERNEL32|USER32|GDI32|ADVAPI32|SHELL32|OLE32)\.dll\b') {
        Write-Host "Static build imported a legacy desktop DLL; switching to UWP store CRT..."
        $staticOk = $false
    }
}

if (-not $staticOk) {
    Write-Host "Building with UWP store CRT (vcvarsall x64 uwp + /MD)..."
    if (Test-Path $exeOut) { Remove-Item $exeOut -Force }
    $cmdStore = Join-Path $workDir "compile_store.bat"
    $batStoreContent = @"
@echo off
call "$vcvarsall" x64 uwp
if errorlevel 1 exit /b 1
cl.exe /nologo /std:c++17 /EHsc /bigobj /O2 /MD /DWINAPI_FAMILY=WINAPI_FAMILY_APP /DXBOX_BACKEND_UWP /DUNICODE /D_UNICODE /DNOMINMAX /I"$srcDir" $extraInc /Fo"$workDir\\" $cppArgs /Fe:"$exeOut" /link /SUBSYSTEM:WINDOWS /APPCONTAINER /MANIFEST:NO /STACK:4194304 /NODEFAULTLIB:kernel32.lib /NODEFAULTLIB:user32.lib /NODEFAULTLIB:gdi32.lib /NODEFAULTLIB:ole32.lib windowsapp.lib d3d11.lib dxgi.lib
if errorlevel 1 exit /b 1
dumpbin.exe /headers /imports "$exeOut" > "$workDir\imports.txt"
"@
    Set-Content -Path $cmdStore -Encoding Ascii -Value $batStoreContent
    & $cmdStore
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path $exeOut)) {
        throw "Compilazione UWP store CRT fallita!"
    }
    Write-Host "--- Store CRT UWP DLL Imports ---"
    Select-String -Path "$workDir\imports.txt" -Pattern '\.dll' | ForEach-Object { Write-Host $_.Line }

    # Includi le DLL *_app.dll di VCLibs direttamente app-local dentro il singolo .msix!
    $bundledAppLocalDlls = $false
    $vcLibsAppx = Get-ChildItem "C:\Program Files (x86)\Microsoft SDKs\Windows Kits\10\ExtensionSDKs\Microsoft.VCLibs\14.0\Appx\Retail\x64" -Filter "Microsoft.VCLibs.x64.14.00.*" -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($vcLibsAppx) {
        $vcZip = Join-Path $workDir "vclibs.zip"
        $vcExt = Join-Path $workDir "vclibs_extracted"
        Copy-Item $vcLibsAppx.FullName -Destination $vcZip -Force
        Expand-Archive -Path $vcZip -DestinationPath $vcExt -Force
        $appDlls = Get-ChildItem $vcExt -Filter "*_app.dll"
        if ($appDlls) {
            foreach ($dll in $appDlls) {
                Copy-Item $dll.FullName -Destination (Join-Path $layoutDir $dll.Name) -Force
                Write-Host "Bundled app-local UWP CRT DLL: $($dll.Name)"
            }
            $bundledAppLocalDlls = $true
        }
    }
    if (-not $bundledAppLocalDlls) {
        $onecoreDlls = Get-ChildItem (Join-Path $vsPath "VC\Redist\MSVC") -Recurse -Filter "*_app.dll" -ErrorAction SilentlyContinue |
            Where-Object { $_.FullName -match '\\x64\\' }
        if ($onecoreDlls) {
            foreach ($dll in $onecoreDlls) {
                Copy-Item $dll.FullName -Destination (Join-Path $layoutDir $dll.Name) -Force
                Write-Host "Bundled onecore UWP CRT DLL: $($dll.Name)"
            }
            $bundledAppLocalDlls = $true
        }
    }
    if (-not $bundledAppLocalDlls) {
        $needVcDepInManifest = $true
    }
}

# 4. Prepara Layout MSIX (AppxManifest.xml + Assets)
Copy-Item -Path (Join-Path $uwpDir "Assets\*.png") -Destination "$layoutDir\Assets\" -Force
$manifestTpl = Get-Content (Join-Path $uwpDir "AppxManifest.template.xml") -Raw
$vcDepXml = ""
if ($needVcDepInManifest) {
    $vcDepXml = '    <PackageDependency Name="Microsoft.VCLibs.140.00" MinVersion="14.0.0.0" Publisher="CN=Microsoft Corporation, O=Microsoft Corporation, L=Redmond, S=Washington, C=US" />'
}
$manifestXml = $manifestTpl.Replace("__VERSION_QUAD__", $versionQuad).Replace("__VCLIBS_DEP__", $vcDepXml)
Set-Content -Path (Join-Path $layoutDir "AppxManifest.xml") -Encoding UTF8 -Value $manifestXml

# 5. Impacchetta in vero formato .msix con MakeAppx.exe
$msixOut = Join-Path $OutDir "LaGuglia_Xbox_x64_${VersionTag}.msix"
& $makeAppx pack /d $layoutDir /p $msixOut /o
if ($LASTEXITCODE -ne 0 -or -not (Test-Path $msixOut)) {
    throw "MakeAppx pack .msix fallito!"
}

# 6. Crea certificato self-signed conforme MSIX e firma con SignTool.exe
$cert = New-SelfSignedCertificate -Type Custom `
    -Subject "CN=Sololuminoso" `
    -KeyUsage DigitalSignature `
    -FriendlyName "LaGuglia Xbox Dev Mode Certificate" `
    -CertStoreLocation "Cert:\CurrentUser\My" `
    -TextExtension @("2.5.29.37={text}1.3.6.1.5.5.7.3.3", "2.5.29.19={text}")

$pfxPath = Join-Path $workDir "LaGugliaXbox.pfx"
$cerOut  = Join-Path $OutDir "LaGuglia_Xbox_x64_${VersionTag}.cer"
$secPwd  = ConvertTo-SecureString -String "LaGugliaXbox2026!" -Force -AsPlainText

Export-PfxCertificate -Cert "Cert:\CurrentUser\My\$($cert.Thumbprint)" -FilePath $pfxPath -Password $secPwd | Out-Null
Export-Certificate -Cert "Cert:\CurrentUser\My\$($cert.Thumbprint)" -FilePath $cerOut | Out-Null

& $signTool sign /fd SHA256 /f $pfxPath /p "LaGugliaXbox2026!" $msixOut
if ($LASTEXITCODE -ne 0) {
    throw "SignTool sign .msix fallito!"
}

# Pulizia file temporanei
if (Test-Path $inlPath) { Remove-Item $inlPath -Force }
Remove-Item $workDir -Recurse -Force
Remove-Item $layoutDir -Recurse -Force

Write-Host "SUCCESS! Created signed Xbox MSIX package: $msixOut"
