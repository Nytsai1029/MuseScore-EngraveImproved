#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float radius;
    float thickness;
    vec2 itemSize;
    vec3 stops;
    vec4 color0;
    vec4 color1;
    vec4 color2;
    vec4 color3;
    vec4 color4;
};

float roundedRectDistance(vec2 pos, vec2 halfSize, float r)
{
    vec2 q = abs(pos) - halfSize + r;
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

// The colors come premultiplied, so they are mixed as they are
vec4 gradientColor(float t)
{
    if (t < stops.x) {
        return mix(color0, color1, t / max(stops.x, 1e-4));
    }
    if (t < stops.y) {
        return mix(color1, color2, (t - stops.x) / max(stops.y - stops.x, 1e-4));
    }
    if (t < stops.z) {
        return mix(color2, color3, (t - stops.y) / max(stops.z - stops.y, 1e-4));
    }
    return mix(color3, color4, (t - stops.z) / max(1.0 - stops.z, 1e-4));
}

void main()
{
    vec2 halfSize = itemSize * 0.5;
    vec2 pos = qt_TexCoord0 * itemSize - halfSize;

    float d = roundedRectDistance(pos, halfSize, min(radius, min(halfSize.x, halfSize.y)));
    float aa = max(fwidth(d), 1e-4);
    float ring = clamp(0.5 - d / aa, 0.0, 1.0) - clamp(0.5 - (d + thickness) / aa, 0.0, 1.0);

    float t = clamp((pos.x + pos.y) / max(itemSize.x + itemSize.y, 1e-4) + 0.5, 0.0, 1.0);
    fragColor = gradientColor(t) * ring * qt_Opacity;
}
