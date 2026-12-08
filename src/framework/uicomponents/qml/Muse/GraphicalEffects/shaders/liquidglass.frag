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
    vec4 lensParams;      // x: bevelHeightRatio, y: baseThicknessPx, z: ior, w: dispersion
    vec4 clarityParams;   // x: interiorBlurMix, y: edgeClarity, z: vibrancySat, w: darkFloorLift
    vec4 adaptParams;     // x: adaptiveAlphaMax, y: paperTintStrength, z: grainAmount, w: darkMode
    vec2 itemSize;
    vec2 hoverPos;
    float qt_Opacity;
    float radius;
    float bevelWidth;
    float hoverLift;
    float dpr;
};

layout(binding = 1) uniform sampler2D source;
layout(binding = 2) uniform sampler2D rawSource;

const vec2 LIGHT_DIR_TOP = vec2(-0.70710678, -0.70710678);
const vec2 LIGHT_DIR_BOT = vec2(0.70710678, 0.70710678);
const vec3 LUMA_WEIGHTS = vec3(0.2126, 0.7152, 0.0722);

// C2-continuous n=4 superellipse (squircle) rounded-box SDF with zero pow() calls.
float sdSquircleBox(vec2 p, vec2 halfSize, float r) {
    vec2 q = abs(p) - (halfSize - vec2(r));
    vec2 c = max(q, vec2(0.0));
    vec2 c2 = c * c;
    vec2 c4 = c2 * c2;
    float cornerDist = sqrt(sqrt(c4.x + c4.y));
    return cornerDist + min(max(q.x, q.y), 0.0) - r;
}

// Analytic outward unit normal and |grad(d)| for sdSquircleBox (scaled by max(q) to avoid underflow).
void sdSquircleBoxGrad(vec2 p, vec2 halfSize, float r, out vec2 normal2D, out float gradLen) {
    vec2 s = vec2(p.x < 0.0 ? -1.0 : 1.0, p.y < 0.0 ? -1.0 : 1.0);
    vec2 q = abs(p) - (halfSize - vec2(r));
    if (q.x > 0.0 && q.y > 0.0) {
        float m = max(q.x, q.y);
        vec2 qn = q / m;
        vec2 qn2 = qn * qn;
        vec2 gRaw = qn2 * qn;
        float gRawLen = length(gRaw);
        normal2D = s * (gRaw / gRawLen);
        float l4 = sqrt(sqrt(qn2.x * qn2.x + qn2.y * qn2.y));
        gradLen = gRawLen / (l4 * l4 * l4);
        return;
    }
    normal2D = (q.x > q.y) ? vec2(s.x, 0.0) : vec2(0.0, s.y);
    gradLen = 1.0;
}

vec4 evalDualShadow(vec2 p, vec2 halfSize, float r) {
    vec4 outShadow = vec4(0.0);

    // Ambient elevation lobe: logistic Gaussian-CDF approximation with smooth cutoff at blur edge
    float ambBlur = shadowParams.y;
    if (ambientColor.a > 0.001 && ambBlur > 0.5) {
        float da = sdSquircleBox(p - vec2(0.0, shadowParams.x), halfSize, r);
        if (da < ambBlur) {
            float sigmaA = max(ambBlur * 0.40, 0.5);
            float fallA = (1.0 / (1.0 + exp(clamp(1.702 * da / sigmaA, -12.0, 12.0))))
                          * (1.0 - smoothstep(ambBlur * 0.72, ambBlur, da));
            outShadow = ambientColor * fallA;
        }
    }

    // Contact elevation lobe: crisp tight shadow directly beneath the glass silhouette
    float conBlur = shadowParams.w;
    if (contactColor.a > 0.001 && conBlur > 0.5) {
        float dc = sdSquircleBox(p - vec2(0.0, shadowParams.z), halfSize, r);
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

vec3 applyAdaptiveGlassBody(vec3 bg, vec2 glassUv, float localLuma) {
    float darkMode = adaptParams.w;

    // Luma-preserving vibrancy saturation boost
    float bgLuma = dot(bg, LUMA_WEIGHTS);
    vec3 vibrantBg = clamp(mix(vec3(bgLuma), bg, clarityParams.z), 0.0, 1.0);

    // Dark-mode deep-floor lift: keeps dark glass floating luminously above #15161A canvas
    // while vanishing over white score paper so refracted dark staves stay razor-crisp
    if (darkMode > 0.5) {
        float darkBackdropMask = (1.0 - smoothstep(0.05, 0.45, bgLuma))
                                 * (1.0 - smoothstep(0.25, 0.70, localLuma));
        vibrantBg = clamp(vibrantBg + vec3(clarityParams.w * darkBackdropMask), 0.0, 1.0);
    }

    // Qt 6 supplies QColor uniforms premultiplied; unpremultiply to modulate opacity adaptively
    vec4 tint = mix(tintTop, tintBottom, clamp(glassUv.y, 0.0, 1.0));
    float baseAlpha = clamp(tint.a, 0.0, 1.0);
    vec3 tintRgb = (baseAlpha > 0.001) ? clamp(tint.rgb / baseAlpha, 0.0, 1.0) : vec3(0.0);

    vec3 effectiveTintRgb = tintRgb;
    float effectiveAlpha = baseAlpha;

    if (darkMode > 0.5) {
        // Crystal-translucent over dark canvas; smoothly ramps dark smoked scrim over white paper
        float paperFactor = smoothstep(0.18, 0.82, localLuma);
        effectiveAlpha = mix(baseAlpha, max(baseAlpha, adaptParams.x), paperFactor);
        effectiveTintRgb = mix(tintRgb, vec3(0.094, 0.102, 0.129), paperFactor * 0.55);
    } else {
        // Luminous white over light canvas; frosts over dark media; subtle cool separation over white paper
        float darkUnderLight = 1.0 - smoothstep(0.15, 0.55, localLuma);
        effectiveAlpha = mix(baseAlpha, max(baseAlpha, adaptParams.x), darkUnderLight);
        float pureWhiteFactor = smoothstep(0.915, 0.985, localLuma);
        effectiveTintRgb = mix(tintRgb, vec3(0.905, 0.925, 0.968), pureWhiteFactor * 0.38);
        effectiveAlpha = clamp(effectiveAlpha + adaptParams.y * pureWhiteFactor, 0.0, 0.96);
    }

    vec3 color = mix(vibrantBg, effectiveTintRgb, effectiveAlpha);

    if (accentTint.a > 0.001) {
        color = accentTint.rgb + color * (1.0 - accentTint.a);
    }

    return color;
}

vec3 applyDitherGrain(vec3 color, vec2 localPx) {
    float grain = adaptParams.z;
    if (grain > 0.0001) {
        vec2 ditherCoord = floor(localPx * max(dpr, 1.0));
        float ign = fract(52.9829189 * fract(dot(ditherCoord, vec2(0.06711056, 0.00583715))));
        color += vec3((ign - 0.5) * (grain * 2.0));
    }
    return color;
}

void main() {
    vec2 safeSize = max(itemSize, vec2(1.0));
    vec2 halfSize = safeSize * 0.5;
    float r = clamp(radius, 0.0, min(halfSize.x, halfSize.y));

    vec2 quadSize = safeSize + shadowPad.zw;
    vec2 localPx = qt_TexCoord0 * quadSize - shadowPad.xy;
    vec2 p = localPx - halfSize;

    float d = sdSquircleBox(p, halfSize, r);
    float aaBase = 0.65 / max(dpr, 1.0);

    // Outer shadow halo fast-path: zero texture fetches, zero SDF gradient
    if (d > aaBase) {
        fragColor = evalDualShadow(p, halfSize, r) * qt_Opacity;
        return;
    }

    vec2 glassUv = localPx / safeSize;
    vec2 baseUv = uvRect.xy + glassUv * uvRect.zw;
    float depthInside = max(-d, 0.0);
    float safeBevel = clamp(bevelWidth, 1.0, max(min(halfSize.x, halfSize.y) * 0.95, 1.0));

    // Single L1-cached mip-5.5 fetch for live local backdrop luminance
    vec2 lumaUv = clamp(baseUv, vec2(0.005), vec2(0.995));
    float localLuma = dot(textureLod(rawSource, lumaUv, 5.5).rgb, LUMA_WEIGHTS);
    vec2 clampedBase = clamp(baseUv, vec2(0.002), vec2(0.998));

    // Flat interior fast-path (0 distortion, 2-3 cached fetches, exact boundary match at u == 1.0)
    if (depthInside >= safeBevel) {
        vec3 blurredCenter = texture(source, clampedBase).rgb;
        vec3 bg = blurredCenter;
        if (clarityParams.x < 0.995) {
            vec3 mildRaw = textureLod(rawSource, clampedBase, 1.85).rgb;
            bg = mix(mildRaw, blurredCenter, clarityParams.x);
        }

        vec3 color = applyAdaptiveGlassBody(bg, glassUv, localLuma);

        // Flat-face Schlick Fresnel F0 = 0.04 subtle sheen matching bevel u == 1.0
        float flatSpec = (adaptParams.w > 0.5) ? 0.008 : 0.012;
        color = 1.0 - (1.0 - color) * (1.0 - vec3(flatSpec));

        // Soft pointer radial surface sheen
        if (hoverLift > 0.001 && hoverPos.x >= 0.0) {
            vec2 pxFromPtr = (glassUv - hoverPos) * safeSize;
            float spotRadius = clamp(min(safeSize.x, safeSize.y) * 1.45, 52.0, 150.0);
            float surfaceGlow = hoverLift * exp(-dot(pxFromPtr, pxFromPtr) / (spotRadius * spotRadius));
            float glowGain = (adaptParams.w > 0.5) ? 0.11 : 0.22;
            vec3 glowLight = vec3(0.95, 0.97, 1.0) * (surfaceGlow * glowGain);
            color = 1.0 - (1.0 - color) * (1.0 - clamp(glowLight, 0.0, 1.0));
        }

        color = applyDitherGrain(color, localPx);
        color = clamp(color, 0.0, 1.0);
        fragColor = vec4(color, 1.0) * qt_Opacity;
        return;
    }

    // Bevel & rim path: squircle meniscus refraction, Cauchy dispersion, dual-angle specular & 3D bevel
    vec2 normal2D;
    float gradLen;
    sdSquircleBoxGrad(p, halfSize, r, normal2D, gradLen);

    float aa = aaBase * gradLen;
    float shapeAlpha = 1.0 - smoothstep(-aa, aa, d);
    if (shapeAlpha <= 0.001) {
        fragColor = evalDualShadow(p, halfSize, r) * qt_Opacity;
        return;
    }

    // Euclidean pixel distance near boundary so 1px hairline thickness stays uniform at 45-deg corners
    float edgeDist = d / mix(1.0, gradLen, smoothstep(-5.0, -1.0, d));

    // Convex squircle meniscus height field h(u) = (1 - (1-u)^4)^(1/4), zero pow()
    float u = clamp(depthInside / safeBevel, 0.0, 1.0);
    float om = 1.0 - u;
    float om2 = om * om;
    float om4 = om2 * om2;
    float h = sqrt(sqrt(max(1.0 - om4, 1e-5)));
    float dhDu = clamp((om2 * om) / max(h * h * h, 0.09), 0.0, 3.2);

    float bevelHeightRatio = lensParams.x;
    float baseThickness = lensParams.y;
    float ior = max(lensParams.z, 1.01);
    float dispScale = lensParams.w;

    // 3D meniscus surface normal & exact Snell's Law projection into isotropic logical-px displacement
    vec3 N = normalize(vec3(normal2D * (bevelHeightRatio * dhDu), 1.0));
    vec3 T = refract(vec3(0.0, 0.0, -1.0), N, 1.0 / ior);
    float glassHeight = baseThickness + (safeBevel * bevelHeightRatio) * h;
    vec2 dispPx = T.xy * (glassHeight / max(-T.z, 0.25));
    vec2 uvPerPx = uvRect.zw / safeSize;
    vec2 dispUv = dispPx * uvPerPx;

    // Anti-flicker trilinear mip LOD + true Cauchy dispersion (n_B > n_G > n_R)
    float slopeNorm = clamp(dhDu / 3.2, 0.0, 1.0);
    float edgeLod = mix(0.85, 1.45, slopeNorm) + (1.0 - clarityParams.y) * 0.45;

    vec2 uvR = clamp(baseUv + dispUv * (1.0 - dispScale), vec2(0.002), vec2(0.998));
    vec2 uvG = clamp(baseUv + dispUv,                     vec2(0.002), vec2(0.998));
    vec2 uvB = clamp(baseUv + dispUv * (1.0 + dispScale), vec2(0.002), vec2(0.998));

    vec3 refractedRaw;
    refractedRaw.r = textureLod(rawSource, uvR, edgeLod).r;
    refractedRaw.g = textureLod(rawSource, uvG, edgeLod).g;
    refractedRaw.b = textureLod(rawSource, uvB, edgeLod).b;

    // Crossfade crisp edge refraction seamlessly into interior clarity (matches u == 1.0 exactly)
    vec3 blurredCenter = texture(source, clampedBase).rgb;
    vec3 interiorBg = blurredCenter;
    if (clarityParams.x < 0.995) {
        vec3 mildRaw = textureLod(rawSource, clampedBase, 1.85).rgb;
        interiorBg = mix(mildRaw, blurredCenter, clarityParams.x);
    }
    vec3 bevelBg = mix(blurredCenter, refractedRaw, clarityParams.y);
    vec3 bg = mix(bevelBg, interiorBg, smoothstep(0.16, 0.96, u));

    vec3 color = applyAdaptiveGlassBody(bg, glassUv, localLuma);

    float darkMode = adaptParams.w;
    float pureWhiteFactor = (darkMode > 0.5) ? 0.0 : smoothstep(0.915, 0.985, localLuma);

    // Inner bevel shadow trough (1.5-4.0 px inset on unlit bevel wall) for sculpted 3D glass thickness
    float troughBand = smoothstep(1.0, 2.3, depthInside) * (1.0 - smoothstep(2.6, 5.2, depthInside));
    float unlitAlign = clamp(dot(normal2D, LIGHT_DIR_BOT) * 0.55 + 0.45, 0.0, 1.0);
    if (darkMode > 0.5) {
        color *= (1.0 - troughBand * unlitAlign * 0.18);
    } else {
        float lightTrough = troughBand * (unlitAlign * 0.065 + pureWhiteFactor * 0.045);
        color = mix(color, color * vec3(0.84, 0.88, 0.96), clamp(lightTrough * 2.2, 0.0, 0.28));
    }

    // 3D Schlick Fresnel + curved meniscus shoulder + subtle edge caustic color-spill
    float oneMinusNz = clamp(1.0 - N.z, 0.0, 1.0);
    float om2f = oneMinusNz * oneMinusNz;
    float fresnel = 0.04 + 0.96 * (om2f * om2f * oneMinusNz);
    float excessFresnel = fresnel - 0.04;
    float bevelFresnel = clamp(excessFresnel * 1.4 + oneMinusNz * 0.32, 0.0, 1.0);

    float causticBand = smoothstep(0.0, 0.85, depthInside) * (1.0 - smoothstep(1.4, 4.5, depthInside));
    float refLuma = dot(refractedRaw, LUMA_WEIGHTS);
    vec3 causticTint = clamp(mix(vec3(refLuma), refractedRaw, 1.45), 0.0, 1.0);
    color += causticTint * (causticBand * oneMinusNz * (darkMode > 0.5 ? 0.24 : 0.14));

    // Opposing dual-angle corner-focused specular rim: top-left primary (1.0) + bottom-right bounce (0.58)
    float align1 = max(dot(normal2D, LIGHT_DIR_TOP), 0.0);
    float align2 = max(dot(normal2D, LIGHT_DIR_BOT), 0.0);
    float spec1 = pow(max(align1, 1e-4), 2.8);
    float spec2 = pow(max(align2, 1e-4), 2.8) * 0.58;
    float dualSpec = clamp(0.16 + spec1 + spec2, 0.0, 1.35);

    float specTopA = specularTopColor.a;
    vec3 specTopRgb = (specTopA > 0.001) ? clamp(specularTopColor.rgb / specTopA, 0.0, 1.0) : vec3(1.0);
    float specBotA = specularBotColor.a;
    vec3 specBotRgb = (specBotA > 0.001) ? clamp(specularBotColor.rgb / specBotA, 0.0, 1.0) : specTopRgb;
    float primaryMix = clamp(spec1 / max(spec1 + spec2, 0.001), 0.0, 1.0);
    vec3 specRgb = mix(specBotRgb, specTopRgb, primaryMix);

    // Crisp inner specular rim inside [-1.6, -0.3] px, unobstructed by outer lock edge
    float innerRimMask = smoothstep(-1.95, -1.05, edgeDist) * (1.0 - smoothstep(-0.72, -0.22, edgeDist));
    float rimGain = (darkMode > 0.5) ? (specTopA * 1.65) : (specTopA * 0.74);
    float fresnelDir = 0.35 + 0.65 * clamp(spec1 + spec2 * 0.75, 0.0, 1.0);
    float flatSpec = (darkMode > 0.5) ? 0.008 : 0.012;
    float specIntensity = flatSpec
                          + innerRimMask * dualSpec * rimGain * (1.0 + hoverLift * 0.18)
                          + bevelFresnel * fresnelDir * (darkMode > 0.5 ? 0.26 : 0.20) * (1.0 + hoverLift * 0.18);
    vec3 specLight = clamp(specRgb * specIntensity, 0.0, 1.0);
    color = 1.0 - (1.0 - color) * (1.0 - specLight);

    // Lively pointer sheen: soft radial surface pool + crisp localized rim catchlight boost
    if (hoverLift > 0.001 && hoverPos.x >= 0.0) {
        vec2 pxFromPtr = (glassUv - hoverPos) * safeSize;
        float dist2 = dot(pxFromPtr, pxFromPtr);
        float spotRadius = clamp(min(safeSize.x, safeSize.y) * 1.45, 52.0, 150.0);
        float rimRadius = clamp(min(safeSize.x, safeSize.y) * 1.15, 42.0, 110.0);
        float surfaceGlow = hoverLift * exp(-dist2 / (spotRadius * spotRadius));
        float rimProx = hoverLift * exp(-dist2 / (rimRadius * rimRadius));
        float glowGain = (darkMode > 0.5) ? 0.11 : 0.22;
        float pointerRim = rimProx * (innerRimMask * 0.62 + bevelFresnel * 0.42);
        vec3 ptrLight = vec3(0.95, 0.97, 1.0)
                        * (surfaceGlow * glowGain + pointerRim * (darkMode > 0.5 ? 0.85 : 0.68));
        color = 1.0 - (1.0 - color) * (1.0 - clamp(ptrLight, 0.0, 1.0));
    }

    // Subtle outer lock hairline strictly outside edgeDist >= -0.38 (never chokes inner specular)
    float outerRimMask = smoothstep(-0.38, 0.12, edgeDist);
    float outerBoost = 1.0 + pureWhiteFactor * 0.25;
    float outerAlpha = clamp(outerBorderColor.a * outerRimMask * outerBoost, 0.0, 1.0);
    vec3 outerRgb = (outerBorderColor.a > 0.001)
                    ? clamp(outerBorderColor.rgb / outerBorderColor.a, 0.0, 1.0)
                    : vec3(0.0);
    color = mix(color, outerRgb, outerAlpha);

    color = applyDitherGrain(color, localPx);
    color = clamp(color, 0.0, 1.0);
    vec4 glassPremul = vec4(color * shapeAlpha, shapeAlpha);

    // Composite elevation shadow strictly along the anti-aliased squircle edge
    if (shapeAlpha < 0.999) {
        vec4 edgeShadow = evalDualShadow(p, halfSize, r);
        fragColor = (glassPremul + edgeShadow * (1.0 - shapeAlpha)) * qt_Opacity;
    } else {
        fragColor = glassPremul * qt_Opacity;
    }
}
