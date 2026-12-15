param(
    [bool]$SkipBuild = $false
)

if (!$SkipBuild) {
    cmake --build --preset debug
}

./build/Debug/app.exe