param(
    [bool]$SkipBuild = $false,
    [bool]$EnableOptimizations = $false
)

if (!$SkipBuild) {
    if ($EnableOptimizations) {
        cmake --preset debug -DDEBUG_OPTIMIZATIONS=ON
    }
    else {
        cmake --preset debug -DDEBUG_OPTIMIZATIONS=OFF
    }

    cmake --build --preset debug
}

./build/Debug/app.exe