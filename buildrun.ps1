
param(
    [bool]$EnableOptimizations = $false
)

$projectDir = Join-Path $PSScriptRoot "My-Progress"
$buildDir = Join-Path $projectDir "build"

$stalePaths = @(
    (Join-Path $buildDir "CMakeCache.txt"),
    (Join-Path $buildDir "CMakeFiles"),
    (Join-Path $buildDir "_deps/glfw-subbuild"),
    (Join-Path $buildDir "_deps/glfw-build")
)

foreach ($path in $stalePaths) {
    if (Test-Path -LiteralPath $path) {
        Remove-Item -LiteralPath $path -Recurse -Force
    }
}

$optimizationValue = if ($EnableOptimizations) { "ON" } else { "OFF" }

Push-Location $projectDir
try {
    cmake --preset vcpkg "-DDEBUG_OPTIMIZATIONS=$optimizationValue"
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }

    cmake --build --preset vcpkg-debug
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}
finally {
    Pop-Location
}

$appDir = Join-Path $buildDir "Debug"
$appPath = Join-Path $appDir "app.exe"

Push-Location $appDir
try {
    & $appPath
    $appExitCode = $LASTEXITCODE
}
finally {
    Pop-Location
}

exit $appExitCode