#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    vec4 tintTop;
    vec4 tintBottom;
    vec4 outerBorderColor;
    vec4 specularTopColor;
    vec4 specularBotColor;
    vec4 accentTint;
    vec4 uvRect;
    vec4 shadowPad;
    vec4 shadowParams;
    vec4 ambientColor;
    vec4 contactColor;
    vec2 itemSize;
    vec2 hoverPos;
    float qt_Opacity;
    float radius;
    float bevelWidth;
    float refraction;
    float dispersion;
    float hoverLift;
    float dpr;
};

layout(binding = 1) uniform sampler2D blurredBackdrop;

const vec2 LIGHT_DIR = vec2(-0.70710678, -0.70710678);

float sdRoundedBox(vec2 p, vec2 halfSize, float r) {
    vec2 q = abs(p) - (halfSize - vec2(r));
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

vec2 sdRoundedBoxGrad(vec2 p, vec2 halfSize, float r) {
    // Avoid zero gradient on centerlines where sign(0.0) == 0.0
    vec2 s = vec2(p.x < 0.0 ? -1.0 : 1.0, p.y < 0.0 ? -1.0 : 1.0);
    vec2 q = abs(p) - (halfSize - vec2(r));
    if (q.x > 0.0 && q.y > 0.0) {
        return s * normalize(q);
    }
    return (q.x > q.y) ? vec2(s.x, 0.0) : vec2(0.0, s.y);
}

vec4 evalDualShadow(vec2 p, vec2 halfSize, float r) {
    vec4 outShadow = vec4(0.0);

    // Ambient elevation lobe: logistic Gaussian-CDF approximation with smooth cutoff at blur edge
    float ambBlur = shadowParams.y;
    if (ambientColor.a > 0.001 && ambBlur > 0.5) {
        float da = sdRoundedBox(p - vec2(0.0, shadowParams.x), halfSize, r);
        if (da < ambBlur) {
            float sigmaA = max(ambBlur * 0.40, 0.5);
            float fallA = (1.0 / (1.0 + exp(clamp(1.702 * da / sigmaA, -12.0, 12.0))))
                          * (1.0 - smoothstep(ambBlur * 0.72, ambBlur, da));
            outShadow = ambientColor * fallA;
        }
    }

    // Contact elevation lobe: tight crisp rim directly under the glass edge
    float conBlur = shadowParams.w;
    if (contactColor.a > 0.001 && conBlur > 0.5) {
        float dc = sdRoundedBox(p - vec2(0.0, shadowParams.z), halfSize, r);
        if (dc < conBlur) {
            float sigmaC = max(conBlur * 0.40, 0.5);
            float fallC = (1.0 / (1.0 + exp(clamp(1.702 * dc / sigmaC, -12.0, 12.0))))
                          * (1.0 - smoothstep(conBlur * 0.72, conBlur, dc));
            vec4 c = contactColor * fallC;
            outShadow = c + outShadow * (1.0 - c.a);
        }
    }

    return outShadow;
}

void main() {
    vec2 safeSize = max(itemSize, vec2(1.0));
    vec2 halfSize = safeSize * 0.5;
    float r = clamp(radius, 0.0, min(halfSize.x, halfSize.y));

    vec2 quadSize = safeSize + shadowPad.zw;
    vec2 localPx = qt_TexCoord0 * quadSize - shadowPad.xy;
    vec2 p = localPx - halfSize;

    float d = sdRoundedBox(p, halfSize, r);
    float aa = 0.65 / max(dpr, 1.0);
    float shapeAlpha = 1.0 - smoothstep(-aa, aa, d);

    // Outer shadow halo: zero texture fetches
    if (shapeAlpha <= 0.001) {
        fragColor = evalDualShadow(p, halfSize, r) * qt_Opacity;
        return;
    }

    vec2 glassUv = localPx / safeSize;
    vec2 baseUv = uvRect.xy + glassUv * uvRect.zw;
    float depthInside = max(-d, 0.0);
    float safeBevel = max(bevelWidth, 1.0);

    // Flat interior fast-path: bevelT == 0 -> single texture fetch, no SDF gradient/pow/shadow
    if (depthInside >= safeBevel) {
        vec2 clampedUv = clamp(baseUv, vec2(0.002), vec2(0.998));
        vec3 bg = texture(blurredBackdrop, clampedUv).rgb;

        // Qt 6 supplies QColor uniforms premultiplied; blend via Porter-Duff source-over
        vec4 tint = mix(tintTop, tintBottom, glassUv.y);
        vec3 color = tint.rgb + bg * (1.0 - tint.a);

        if (accentTint.a > 0.001) {
            color = accentTint.rgb + color * (1.0 - accentTint.a);
        }

        // Preserve Schlick Fresnel 0.04 * 0.14 = 0.0056 floor without interior normal discontinuity
        vec4 flatRim = mix(specularBotColor, specularTopColor, 0.5);
        float flatAlpha = clamp(flatRim.a * 0.0056, 0.0, 1.0);
        color = clamp(flatRim.rgb * 0.0056, 0.0, 1.0) + color * (1.0 - flatAlpha);

        if (hoverLift > 0.001 && hoverPos.x >= 0.0) {
            float distToMouse = length((glassUv - hoverPos) * safeSize);
            float hoverSpot = hoverLift * exp(-distToMouse * distToMouse / (max(safeSize.x, 80.0) * 60.0));
            color += specularTopColor.rgb * (hoverSpot * 0.18);
        }

        color = clamp(color, 0.0, 1.0);
        fragColor = vec4(color, 1.0) * qt_Opacity;
        return;
    }

    // Bevel & rim path: convex edge refraction, chromatic dispersion, Fresnel & lock hairline
    float bevelT = 1.0 - smoothstep(0.0, safeBevel, depthInside);
    vec2 normal2D = sdRoundedBoxGrad(p, halfSize, r);

    vec3 bg;
    if (bevelT > 0.001) {
        float slope = bevelT * bevelT * (3.0 - 2.0 * bevelT);
        vec2 refractOffset = -normal2D * (slope * refraction);
        vec2 uvR = clamp(baseUv + refractOffset * (1.0 + dispersion * 12.0), vec2(0.002), vec2(0.998));
        vec2 uvG = clamp(baseUv + refractOffset,                              vec2(0.002), vec2(0.998));
        vec2 uvB = clamp(baseUv + refractOffset * (1.0 - dispersion * 12.0), vec2(0.002), vec2(0.998));

        bg.r = texture(blurredBackdrop, uvR).r;
        bg.g = texture(blurredBackdrop, uvG).g;
        bg.b = texture(blurredBackdrop, uvB).b;
    } else {
        bg = texture(blurredBackdrop, clamp(baseUv, vec2(0.002), vec2(0.998))).rgb;
    }

    vec4 tint = mix(tintTop, tintBottom, glassUv.y);
    vec3 color = tint.rgb + bg * (1.0 - tint.a);

    if (accentTint.a > 0.001) {
        color = accentTint.rgb + color * (1.0 - accentTint.a);
    }

    // Schlick Fresnel + 45-degree top-left specular inner rim + subtle bottom bounce
    float innerRimMask = smoothstep(-2.1, -1.15, d) * (1.0 - smoothstep(-1.15, -0.35, d));
    float topLeftAlign = clamp(dot(normal2D, LIGHT_DIR) * 0.5 + 0.5, 0.0, 1.0);
    float fresnel = 0.04 + 0.96 * (bevelT * bevelT * bevelT);

    vec4 rimColor = mix(specularBotColor, specularTopColor, pow(max(topLeftAlign, 0.0001), 1.35));
    float rimStrength = innerRimMask * (1.0 + hoverLift * 0.25) + fresnel * 0.14;
    float rimAlpha = clamp(rimColor.a * rimStrength, 0.0, 1.0);
    color = clamp(rimColor.rgb * rimStrength, 0.0, 1.0) + color * (1.0 - rimAlpha);

    if (hoverLift > 0.001 && hoverPos.x >= 0.0) {
        float distToMouse = length((glassUv - hoverPos) * safeSize);
        float hoverSpot = hoverLift * exp(-distToMouse * distToMouse / (max(safeSize.x, 80.0) * 60.0));
        color += specularTopColor.rgb * (hoverSpot * 0.18);
    }

    // 1px outer lock hairline prevents whiteout over pure white score paper
    float outerRimMask = smoothstep(-1.25, -0.45, d);
    color = outerBorderColor.rgb * outerRimMask + color * (1.0 - outerBorderColor.a * outerRimMask);

    color = clamp(color, 0.0, 1.0);
    vec4 glassPremul = vec4(color * shapeAlpha, shapeAlpha);

    // Composite shadow strictly along the 1px anti-aliased edge
    if (shapeAlpha < 0.999) {
        vec4 edgeShadow = evalDualShadow(p, halfSize, r);
        fragColor = (glassPremul + edgeShadow * (1.0 - shapeAlpha)) * qt_Opacity;
    } else {
        fragColor = glassPremul * qt_Opacity;
    }
}
