param(
    [bool]$EnableOptimizations = $false
)

if ($EnableOptimizations) {
    cmake --preset default -DDEBUG_OPTIMIZATIONS=ON
}
else {
    cmake --preset default -DDEBUG_OPTIMIZATIONS=OFF
}

cmake --build --preset debug

Push-Location ./build/Debug
try {
    ./app.exe
}
finally {
    Pop-Location   # return to the original directory afterwards
}