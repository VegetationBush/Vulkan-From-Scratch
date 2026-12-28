$projectDir = Join-Path $PSScriptRoot "My-Progress"
$buildDir = Join-Path $projectDir "build"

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