@echo off
type nul >"星盘着色器.inc"
for %%E in (ModelVS SkyVS DepthVS) do (
 fxc /nologo /T vs_5_0 /E %%E /Vn %%E /Fh %%E.h "%SRC%\星盘.hlsl" || exit /b 1
 echo #include "%%E.h">>"星盘着色器.inc"
)
for %%E in (ModelPS SkyPS DepthPS QuadPS CasterPS LuminousPS ScatterPS) do (
 fxc /nologo /T ps_5_0 /E %%E /Vn %%E /Fh %%E.h "%SRC%\星盘.hlsl" || exit /b 1
 echo #include "%%E.h">>"星盘着色器.inc"
)
for %%E in (SurfaceVS OutfitVS OutfitGIVS OutfitWaveVS) do (
 fxc /nologo /T vs_5_0 /E %%E /Vn %%E /Fh %%E.h "%SRC%\通用材质.hlsl" || exit /b 1
 echo #include "%%E.h">>"星盘着色器.inc"
)
for %%E in (SurfacePS) do (
 fxc /nologo /T ps_5_0 /E %%E /Vn %%E /Fh %%E.h "%SRC%\通用材质.hlsl" || exit /b 1
 echo #include "%%E.h">>"星盘着色器.inc"
)
exit /b 0
