param(
    [switch]$OnlyTests,
    [switch]$OnlyApp,
    [switch]$Clean,
    [string]$MingwBin
)

if ($OnlyTests -and $OnlyApp) {
    throw "Cannot specify both -OnlyTests and -OnlyApp."
}

$ErrorActionPreference = "Stop"

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
Push-Location $repoRoot
try {
    $clionMingw = "C:\Program Files\JetBrains\CLion 2025.2.3\bin\mingw\bin"
    if ($MingwBin) {
        if (-not (Test-Path (Join-Path $MingwBin "gcc.exe"))) {
            throw "Specified -MingwBin does not contain gcc.exe: $MingwBin"
        }
        $resolvedMingw = $MingwBin
    } elseif ($env:MINGW_BIN -and (Test-Path (Join-Path $env:MINGW_BIN "gcc.exe"))) {
        $resolvedMingw = $env:MINGW_BIN
    } elseif (Test-Path (Join-Path $clionMingw "gcc.exe")) {
        $resolvedMingw = $clionMingw
    } else {
        $gccCmd = Get-Command "gcc.exe" -ErrorAction SilentlyContinue
        if ($gccCmd) {
            $resolvedMingw = Split-Path $gccCmd.Source -Parent
        } else {
            throw "MinGW bin directory not found. Pass -MingwBin <path>, set MINGW_BIN, or add gcc.exe to PATH."
        }
    }

    $env:PATH = "$resolvedMingw;" + $env:PATH
    $gcc     = Join-Path $resolvedMingw "gcc.exe"
    $gxx     = Join-Path $resolvedMingw "g++.exe"
    $windres = Join-Path $resolvedMingw "windres.exe"

    $buildDir = Join-Path $repoRoot "build"
    $objRoot  = Join-Path $buildDir "obj"
    $sdl3Dll  = Join-Path $buildDir "SDL3.dll"
    if (-not (Test-Path $sdl3Dll)) {
        throw "build\SDL3.dll not found at '$sdl3Dll'. Please place SDL3.dll into build\ before linking."
    }

    if ($Clean -and (Test-Path $objRoot)) {
        Remove-Item -Recurse -Force $objRoot
    }
    New-Item -ItemType Directory -Force -Path $objRoot | Out-Null

    # Parse ClCompile entries from win32\sdlpal.vcxproj
    [xml]$vcx = Get-Content (Join-Path $repoRoot "win32\sdlpal.vcxproj")
    $compileNodes = $vcx.Project.ItemGroup.ClCompile
    $appSources = @()
    $testSources = @()
    foreach ($node in $compileNodes) {
        $inc = $node.Include
        if (-not $inc) { continue }
        if ($inc -match '^\.\.\\') {
            $fullPath = Join-Path $repoRoot ($inc -replace '^\.\.\\', '')
        } else {
            $fullPath = Join-Path (Join-Path $repoRoot "win32") $inc
        }
        if ($inc -match 'googletest') { continue }
        elseif ($inc -match '^..\\tests\\') { $testSources += $fullPath }
        else { $appSources += $fullPath }
    }

    $baseInc = @(
        "-Iwin32", "-I.", "-Isdl_compat", "-I3rd/SDL/include",
        "-Iliboggvorbis/include", "-Ilibopusfile/include", "-Itimidity"
    )
    $commonDefs = @("-DUSE_SDL3=1", "-DPAL_HAS_PLATFORM_SPECIFIC_UTILS", "-D_CRT_SECURE_NO_WARNINGS", "-O2", "-g")

    function Needs-Compile($src, $obj) {
        if (-not (Test-Path $obj)) { return $true }
        $srcTime = (Get-Item $src).LastWriteTimeUtc
        $objTime = (Get-Item $obj).LastWriteTimeUtc
        if ($srcTime -gt $objTime) { return $true }
        # Recompile root/win32/tests sources if any local header is newer than $obj
        if ($src -notmatch '\\(adplug|liboggvorbis|libopusfile|libmad|timidity)\\') {
            $latestHdr = (Get-ChildItem -Path $repoRoot -Filter "*.h" | Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1).LastWriteTimeUtc
            if ($latestHdr -gt $objTime) { return $true }
        }
        return $false
    }

    function Compile-Source($src, $obj, $extraFlags) {
        $ext = [System.IO.Path]::GetExtension($src).ToLowerInvariant()
        $isCpp = ($ext -eq ".cpp" -or $ext -eq ".cc")
        $compiler = if ($isCpp) { $gxx } else { $gcc }
        $stdFlag = if ($isCpp) { "-std=c++14" } else { "-std=gnu99" }
        $flags = @()
        $flags += $baseInc
        $flags += $commonDefs
        if ($src -match '\\liboggvorbis\\') {
            $flags += "-Iliboggvorbis/src"
        }
        if ($src -match '\\libopusfile\\') {
            $flags += @("-Ilibopusfile/src", "-Ilibopusfile/celt", "-Ilibopusfile/silk", "-Ilibopusfile/silk/float", "-DHAVE_CONFIG_H")
        }
        if ($extraFlags) { $flags += $extraFlags }
        $warnFlag = if ($src -notmatch '\\(adplug|liboggvorbis|libopusfile|libmad|timidity)\\') { "-Wall" } else { "-w" }
        $flags += @($stdFlag, $warnFlag, "-fno-strict-aliasing", "-c", $src, "-o", $obj)

        & $compiler @flags
        if ($LASTEXITCODE -ne 0) {
            throw "Compile failed ($LASTEXITCODE): $src"
        }
    }

    $linkLibs = @(
        "build\SDL3.dll",
        "-lopengl32", "-lm", "-lwinmm", "-lole32", "-loleaut32",
        "-limm32", "-lcomctl32", "-lcomdlg32", "-luuid", "-ldxguid", "-lversion", "-lsetupapi",
        "-static", "-static-libgcc", "-static-libstdc++", "-lpthread"
    )

    $appObjs = @()
    if (-not $OnlyTests) {
        foreach ($src in $appSources) {
            $relName = $src.Substring($repoRoot.Length + 1) -replace '[\\/:]', '_'
            $obj = Join-Path $objRoot "$relName.o"
            if (Needs-Compile $src $obj) {
                Write-Host "[CC] $relName"
                Compile-Source $src $obj @()
            }
            $appObjs += $obj
        }

        # Resource file for sdlpal.exe
        $rcTmp = Join-Path $objRoot "sdlpal_ext.rc"
        $resObj = Join-Path $objRoot "sdlpal_res.o"
        $rcSrc = Join-Path $repoRoot "win32\sdlpal.rc"
        if ((-not (Test-Path $resObj)) -or ((Get-Item $rcSrc).LastWriteTimeUtc -gt (Get-Item $resObj).LastWriteTimeUtc)) {
            Write-Host "[RC] win32\sdlpal.rc"
            $rcText = [System.IO.File]::ReadAllText($rcSrc, [System.Text.Encoding]::Default)
            $rcText = $rcText.Replace('" PAL_LOCALIZATION_EXT "', 'slf')
            [System.IO.File]::WriteAllText($rcTmp, $rcText, [System.Text.Encoding]::Default)
            & $windres -Iwin32 -I. -i $rcTmp -o $resObj
            if ($LASTEXITCODE -ne 0) { throw "windres failed" }
        }

        Write-Host "[LD] build\sdlpal.exe"
        $ldArgs = @() + $appObjs + @($resObj, "-o", "build\sdlpal.exe", "-mwindows") + $linkLibs
        & $gxx @ldArgs
        if ($LASTEXITCODE -ne 0) { throw "Linking build\sdlpal.exe failed" }
    }

    if (-not $OnlyApp) {
        # Test objects (all app sources + tests compiled with -DUNIT_TEST=1 like Test|x64)
        $testObjRoot = Join-Path $objRoot "test_objs"
        New-Item -ItemType Directory -Force -Path $testObjRoot | Out-Null

        $testExeObjs = @()
        foreach ($src in $appSources) {
            $relName = $src.Substring($repoRoot.Length + 1) -replace '[\\/:]', '_'
            # Third-party audio libraries don't depend on UNIT_TEST; reuse their release objects if present
            if ($src -match '\\(adplug|liboggvorbis|libopusfile|libmad|timidity)\\' -and (Test-Path (Join-Path $objRoot "$relName.o"))) {
                $testExeObjs += (Join-Path $objRoot "$relName.o")
                continue
            }
            $obj = Join-Path $testObjRoot "$relName.o"
            if (Needs-Compile $src $obj) {
                Write-Host "[CC-TEST] $relName"
                Compile-Source $src $obj @("-DUNIT_TEST=1", "-I3rd/googletest/googletest/include")
            }
            $testExeObjs += $obj
        }

        $gtestSrc = Join-Path $repoRoot "3rd\googletest\googletest\src\gtest-all.cc"
        $gtestObj = Join-Path $objRoot "gtest-all.cc.o"
        if (Needs-Compile $gtestSrc $gtestObj) {
            Write-Host "[CC-TEST] gtest-all.cc"
            & $gxx -std=c++14 -O2 -g -I3rd/googletest/googletest/include -I3rd/googletest/googletest -c $gtestSrc -o $gtestObj
            if ($LASTEXITCODE -ne 0) { throw "Compile failed: gtest-all.cc" }
        }

        $testObjs = @($gtestObj)
        foreach ($src in $testSources) {
            $relName = $src.Substring($repoRoot.Length + 1) -replace '[\\/:]', '_'
            $obj = Join-Path $testObjRoot "$relName.o"
            if (Needs-Compile $src $obj) {
                Write-Host "[CC-TEST] $relName"
                Compile-Source $src $obj @("-DUNIT_TEST=1", "-I3rd/googletest/googletest/include")
            }
            $testObjs += $obj
        }

        $testExeObjs += $testObjs

        Write-Host "[LD] build\sdlpal-tests.exe"
        $ldTestArgs = @() + $testExeObjs + @("-o", "build\sdlpal-tests.exe") + $linkLibs
        $rspPath = Join-Path $objRoot "test_link.rsp"
        ($ldTestArgs | ForEach-Object { '"' + ($_ -replace '\\', '/') + '"' }) | Set-Content -Path $rspPath -Encoding ASCII
        & $gxx "@$rspPath"
        if ($LASTEXITCODE -ne 0) { throw "Linking build\sdlpal-tests.exe failed" }
    }

    Write-Host "BUILD SUCCESS"
}
finally {
    Pop-Location
}
