$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
function Get-GraphicsDependency($name, $repo, $tag) {
    $path = Join-Path 'external' $name
    if (Test-Path -LiteralPath "$path/CMakeLists.txt") { return }
    git clone --depth 1 --branch $tag "https://github.com/$repo.git" $path
    if ($LASTEXITCODE) { throw "Could not download $name" }
}
Get-GraphicsDependency 'glfw' 'glfw/glfw' '3.4'
Get-GraphicsDependency 'freeglut' 'freeglut/freeglut' 'v3.6.0'
Get-GraphicsDependency 'glm' 'g-truc/glm' '1.0.1'
if (!(Test-Path 'external/glad/include/glad/gl.h')) {
    New-Item -ItemType Directory -Force 'external/glad/include/glad' | Out-Null
    Copy-Item -LiteralPath 'external/glfw/deps/glad/gl.h' -Destination 'external/glad/include/glad/gl.h'
}
