param(
    [bool]$EnableOptimizations = $false
)

$buildDir = Join-Path $PSScriptRoot "build"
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
cmake --preset default "-DDEBUG_OPTIMIZATIONS=$optimizationValue"
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

cmake --build --preset debug
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

Push-Location (Join-Path $buildDir "Debug")
try {
    & (Join-Path $buildDir "Debug/app.exe")
    exit $LASTEXITCODE
}
finally {
    Pop-Location   # return to the original directory afterwards
}