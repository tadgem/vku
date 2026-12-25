#pragma once

// GLSL sources for the built-in Im3d renderer. They are compiled at runtime by
// shaderc when VKU_RT_SHADER_COMPILATION is enabled.
namespace vku::im3d_shaders
{
inline constexpr const char* TrisVert = R"GLSL(#version 450
#define kAntialiasing 2.0

struct VertexData
{
    vec4 m_positionSize;
    uint m_color;
};

layout(std430, set = 0, binding = 0) readonly buffer VertexDataBlock
{
    VertexData uVertexData[];
} vertexBlock;

layout(set = 0, binding = 1) uniform CameraDataBlock
{
    mat4 uViewProjMatrix;
    vec2 uViewport;
};

layout(location = 0) in vec4 aPosition;

layout(location = 1) noperspective out float vSize;
layout(location = 2) smooth out vec4  vColor;

vec4 UintToRgba(uint _u)
{
    vec4 ret = vec4(0.0);
    ret.r = float((_u & 0xff000000u) >> 24u) / 255.0;
    ret.g = float((_u & 0x00ff0000u) >> 16u) / 255.0;
    ret.b = float((_u & 0x0000ff00u) >> 8u)  / 255.0;
    ret.a = float((_u & 0x000000ffu) >> 0u)  / 255.0;
    return ret;
}

void main()
{
    int vid = gl_InstanceIndex * 3 + gl_VertexIndex;
    vColor = UintToRgba(vertexBlock.uVertexData[vid].m_color);
    gl_Position = uViewProjMatrix * vec4(vertexBlock.uVertexData[vid].m_positionSize.xyz, 1.0);
}
)GLSL";

inline constexpr const char* TrisFrag = R"GLSL(#version 450
#define kAntialiasing 2.0
layout(location = 1) noperspective in float vSize;
layout(location = 2) smooth in vec4  vColor;
layout(location = 0) out vec4 fResult;
void main()
{
    fResult = vColor;
}
)GLSL";

inline constexpr const char* LinesVert = R"GLSL(#version 450
#define kAntialiasing 2.0

struct VertexData
{
    vec4 m_positionSize;
    uint m_color;
};

layout(std430, set = 0, binding = 0) readonly buffer VertexDataBlock
{
    VertexData uVertexData[];
} vertexBlock;

layout(set = 0, binding = 1) uniform CameraDataBlock
{
    mat4 ViewProjMatrix;
    vec2 Viewport;
} uCameraData;

layout(location = 0) in vec4 aPosition;

layout(location = 0) noperspective out float vEdgeDistance;
layout(location = 1) noperspective out float vSize;
layout(location = 2) smooth out vec4  vColor;

vec4 UintToRgba(uint _u)
{
    vec4 ret = vec4(0.0);
    ret.r = float((_u & 0xff000000u) >> 24u) / 255.0;
    ret.g = float((_u & 0x00ff0000u) >> 16u) / 255.0;
    ret.b = float((_u & 0x0000ff00u) >> 8u)  / 255.0;
    ret.a = float((_u & 0x000000ffu) >> 0u)  / 255.0;
    return ret;
}

void main()
{
    int vid0 = gl_InstanceIndex * 2;
    int vid1 = vid0 + 1;
    int vid  = (gl_VertexIndex % 2 == 0) ? vid0 : vid1;

    vColor = UintToRgba(vertexBlock.uVertexData[vid].m_color);
    vSize = vertexBlock.uVertexData[vid].m_positionSize.w;
    vColor.a *= smoothstep(0.0, 1.0, vSize / kAntialiasing);
    vSize = max(vSize, kAntialiasing);
    vEdgeDistance = vSize * aPosition.y;

    vec4 pos0 = uCameraData.ViewProjMatrix * vec4(vertexBlock.uVertexData[vid0].m_positionSize.xyz, 1.0);
    vec4 pos1 = uCameraData.ViewProjMatrix * vec4(vertexBlock.uVertexData[vid1].m_positionSize.xyz, 1.0);
    vec2 dir = (pos0.xy / pos0.w) - (pos1.xy / pos1.w);
    dir = normalize(vec2(dir.x, dir.y * uCameraData.Viewport.y / uCameraData.Viewport.x));
    vec2 tng = vec2(-dir.y, dir.x) * vSize / uCameraData.Viewport;

    gl_Position = (gl_VertexIndex % 2 == 0) ? pos0 : pos1;
    gl_Position.xy += tng * aPosition.y * gl_Position.w;
}
)GLSL";

inline constexpr const char* LinesFrag = R"GLSL(#version 450
#define kAntialiasing 2.0
layout(location = 0) noperspective in float vEdgeDistance;
layout(location = 1) noperspective in float vSize;
layout(location = 2) smooth in vec4  vColor;
layout(location = 0) out vec4 fResult;
void main()
{
    fResult = vColor;
    float d = abs(vEdgeDistance) / vSize;
    d = smoothstep(1.0, 1.0 - (kAntialiasing / vSize), d);
    fResult.a = 1.0;
}
)GLSL";

inline constexpr const char* PointsVert = R"GLSL(#version 450
#define kAntialiasing 2.0

struct VertexData
{
    vec4 m_positionSize;
    uint m_color;
};

layout(std430, set = 0, binding = 0) readonly buffer VertexDataBlock
{
    VertexData uVertexData[];
} vertexBlock;

layout(set = 0, binding = 1) uniform CameraDataBlock
{
    mat4 uViewProjMatrix;
    vec2 uViewport;
};

layout(location = 0) in vec4 aPosition;

layout(location = 0) noperspective out vec2 vUv;
layout(location = 1) noperspective out float vSize;
layout(location = 2) smooth out vec4  vColor;

vec4 UintToRgba(uint _u)
{
    vec4 ret = vec4(0.0);
    ret.r = float((_u & 0xff000000u) >> 24u) / 255.0;
    ret.g = float((_u & 0x00ff0000u) >> 16u) / 255.0;
    ret.b = float((_u & 0x0000ff00u) >> 8u)  / 255.0;
    ret.a = float((_u & 0x000000ffu) >> 0u)  / 255.0;
    return ret;
}

void main()
{
    int vid = gl_InstanceIndex;
    vSize = max(vertexBlock.uVertexData[vid].m_positionSize.w, kAntialiasing);
    vColor = UintToRgba(vertexBlock.uVertexData[vid].m_color);
    vColor.a *= smoothstep(0.0, 1.0, vSize / kAntialiasing);
    gl_Position = uViewProjMatrix * vec4(vertexBlock.uVertexData[vid].m_positionSize.xyz, 1.0);
    vec2 scale = 1.0 / uViewport * vSize;
    gl_Position.xy += aPosition.xy * scale * gl_Position.w;
    vUv = aPosition.xy * 0.5 + 0.5;
}
)GLSL";

inline constexpr const char* PointsFrag = R"GLSL(#version 450
#define kAntialiasing 2.0
layout(location = 0) noperspective in vec2 vUv;
layout(location = 1) noperspective in float vSize;
layout(location = 2) smooth in vec4  vColor;
layout(location = 0) out vec4 fResult;
void main()
{
    fResult = vColor;
    float d = length(vUv - vec2(0.5));
    d = smoothstep(0.5, 0.5 - (kAntialiasing / vSize), d);
    fResult.a = 1.0;
}
)GLSL";
}  // namespace vku::im3d_shaders
