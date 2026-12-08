#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    vec2 texelStep;
    float qt_Opacity;
    float sourceLod;
    float brightness;
    float saturation;
    float gradeEnabled;
};

layout(binding = 1) uniform sampler2D source;

// 17-tap 1D Gaussian (sigma = 4.0 texels @ 0.25x = 16.0 logical px) packed into 9 bilinear fetches.
const float W0 = 0.103154;
const float W1 = 0.191011;
const float W2 = 0.140429;
const float W3 = 0.080715;
const float W4 = 0.036268;

const float O1 = 1.476580;
const float O2 = 3.445530;
const float O3 = 5.414899;
const float O4 = 7.384912;

void main() {
    vec2 uv = qt_TexCoord0;
    vec4 acc = textureLod(source, uv, sourceLod) * W0;
    acc += (textureLod(source, uv + texelStep * O1, sourceLod)
          + textureLod(source, uv - texelStep * O1, sourceLod)) * W1;
    acc += (textureLod(source, uv + texelStep * O2, sourceLod)
          + textureLod(source, uv - texelStep * O2, sourceLod)) * W2;
    acc += (textureLod(source, uv + texelStep * O3, sourceLod)
          + textureLod(source, uv - texelStep * O3, sourceLod)) * W3;
    acc += (textureLod(source, uv + texelStep * O4, sourceLod)
          + textureLod(source, uv - texelStep * O4, sourceLod)) * W4;

    if (gradeEnabled > 0.5) {
        vec3 maxRgb = vec3(clamp(acc.a, 0.0, 1.0));
        vec3 rgb = clamp(acc.rgb + vec3(brightness * acc.a), vec3(0.0), maxRgb);
        float luma = dot(rgb, vec3(0.2126, 0.7152, 0.0722));
        rgb = clamp(mix(vec3(luma), rgb, 1.0 + saturation), vec3(0.0), maxRgb);
        acc.rgb = rgb;
    }

    fragColor = acc * qt_Opacity;
}
