#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float radius;
    float strength;     // 0: nothing changes, 1: the full lens
    float magnification;
    float bevel;
    float dispersion;
    vec2 itemSize;
    vec4 thumbRect;     // center x, center y, half width, half height
};

layout(binding = 1) uniform sampler2D source;

float roundedRectDistance(vec2 pos, vec2 halfSize, float r)
{
    vec2 q = abs(pos) - halfSize + r;
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

vec4 content(vec2 px)
{
    vec2 uv = px / itemSize;
    vec2 inside = step(vec2(0.0), uv) * step(uv, vec2(1.0));
    return texture(source, clamp(uv, 0.0, 1.0)) * inside.x * inside.y;
}

void main()
{
    vec2 px = qt_TexCoord0 * itemSize;
    vec2 pos = px - thumbRect.xy;
    vec2 halfSize = max(thumbRect.zw, vec2(1.0));

    float r = min(radius, min(halfSize.x, halfSize.y));
    float d = roundedRectDistance(pos, halfSize, r);
    float inside = clamp(0.5 - d, 0.0, 1.0);

    vec4 plain = content(px);
    if (inside <= 0.0 || strength <= 0.001) {
        fragColor = plain * qt_Opacity;
        return;
    }

    // The labels grow in the middle of the lens and are pressed together towards its rim, so that they enter
    // and leave it without a jump: at the rim, what is seen is what is there
    float depth = clamp(-d / max(bevel, 1.0), 0.0, 1.0);
    float grow = smoothstep(0.0, 1.0, depth) * magnification * strength;
    vec2 seen = thumbRect.xy + pos / (1.0 + grow);

    vec2 split = pos / halfSize * dispersion * strength * (1.0 - depth);
    vec4 center = content(seen);
    vec4 red = content(seen - split);
    vec4 blue = content(seen + split);
    vec4 lens = vec4(red.r, center.g, blue.b, max(center.a, max(red.a, blue.a) * 0.6));

    fragColor = mix(plain, lens, inside) * qt_Opacity;
}
