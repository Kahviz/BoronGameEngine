@echo off

set GLSLANG=C:\VulkanSDK\1.4.335.0\Bin\glslangValidator.exe

REM VertexShader
%GLSLANG% -V vertex.glsl ^
    --target-env vulkan1.2 ^
    -S vert ^
    --vn VertexShader ^
    -o VertexShader.h

(
echo #include "cstdint"
type VertexShader.h
) > VertexShader.tmp
move /Y VertexShader.tmp VertexShader.h >nul


REM FragmentShader

%GLSLANG% -V fragment.glsl ^
    --target-env vulkan1.2 ^
    -S frag ^
    --vn FragmentShader ^
    -o FragmentShader.h
(
echo #include "cstdint"
type FragmentShader.h
) > FragmentShader.tmp
move /Y FragmentShader.tmp FragmentShader.h >nul


REM TextVertexShader

%GLSLANG% -V textVertexShader.glsl ^
    --target-env vulkan1.2 ^
    -S vert ^
    --vn TextVertexShader ^
    -o TextVertexShader.h

(
echo #include "cstdint"
type TextVertexShader.h
) > TextVertexShader.tmp
move /Y TextVertexShader.tmp TextVertexShader.h >nul

REM TextFragmentShader

%GLSLANG% -V textFragmentShader.glsl ^
    --target-env vulkan1.2 ^
    -S frag ^
    --vn TextFragmentShader ^
    -o TextFragmentShader.h
(
echo #include "cstdint"
type TextFragmentShader.h
) > TextFragmentShader.tmp
move /Y TextFragmentShader.tmp TextFragmentShader.h >nul

echo Compiled!
pause