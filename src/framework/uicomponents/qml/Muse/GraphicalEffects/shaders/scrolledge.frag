#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 uvRect;        // the place of the item in the backdrop: x, y, width, height
    vec4 tint;
};

layout(binding = 1) uniform sampler2D source;

void main()
{
    // The blur is full at the edge of the window and is gone at the end of the item
    float t = clamp(qt_TexCoord0.y, 0.0, 1.0);
    float cover = 1.0 - smoothstep(0.30, 1.0, t);

    // The picture is taken from a little further inside: a frame around the window would shine through as a glow
    vec2 place = vec2(qt_TexCoord0.x, mix(0.45, 1.0, t));
    vec2 uv = clamp(uvRect.xy + place * uvRect.zw, vec2(0.002), vec2(0.998));
    vec3 blurred = textureLod(source, uv, mix(1.4, 0.0, t)).rgb;

    // The tint is premultiplied
    vec3 color = tint.rgb * cover + blurred * (1.0 - tint.a * cover);
    fragColor = vec4(color, 1.0) * cover * qt_Opacity;
}
