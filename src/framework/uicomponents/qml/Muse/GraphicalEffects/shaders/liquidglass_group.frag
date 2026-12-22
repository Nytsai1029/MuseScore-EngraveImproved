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
    vec4 toneRange;       // x: darkest, y: brightest backdrop of the bold glass; z: how clear its rim is; w: reserved
    vec4 adaptParams;     // x: adaptiveAlphaMax, y: paperTintStrength, z: boldness, w: darkMode
    vec4 shape0;          // (cx, cy, halfW, halfH) in group local logical px; halfW <= 0 => inactive
    vec4 shape1;
    vec4 shape2;
    vec4 shape3;
    vec4 radii;           // (r0, r1, r2, r3)
    vec4 accentWeights;   // per-shape accent tint weights (0..1)
    vec2 itemSize;
    vec2 hoverPos;
    float qt_Opacity;
    float bevelWidth;
    float hoverLift;
    float dpr;
    float mergeK;         // C2 polynomial smooth-min merge radius in logical px
};

layout(binding = 1) uniform sampler2D source;
layout(binding = 2) uniform sampler2D rawSource;

const vec2 LIGHT_DIR_TOP = vec2(-0.70710678, -0.70710678);
const vec2 LIGHT_DIR_BOT = vec2(0.70710678, 0.70710678);
const vec3 LUMA_WEIGHTS = vec3(0.2126, 0.7152, 0.0722);

// Continuous n=4 squircle for rounded rectangles, smoothly becoming a true semicircular Capsule (n=2)
// for full-height pills so outer glass capsules stay 100% concentric with circular inner controls.
float sdSquircleBox(vec2 p, vec2 halfSize, float r) {
    float minHalf = min(halfSize.x, halfSize.y);
    float cr = clamp(r, 0.0, minHalf);
    float capsuleMix = smoothstep(minHalf * 0.84, minHalf * 0.98, cr);
    vec2 q = abs(p) - (halfSize - vec2(cr));
    vec2 c = max(q, vec2(0.0));
    vec2 c2 = c * c;
    vec2 c4 = c2 * c2;
    float dSquircle = sqrt(sqrt(c4.x + c4.y));
    float dCircle = length(c);
    float cornerDist = mix(dSquircle, dCircle, capsuleMix);
    return cornerDist + min(max(q.x, q.y), 0.0) - cr;
}

// C2 cubic polynomial smooth minimum (liquid surface-tension bridge between neighboring capsules).
float sminCubic(float a, float b, float k, out float blend) {
    float h = max(k - abs(a - b), 0.0) / max(k, 1e-4);
    float m = h * h * h * 0.5;
    float s = m * k * (1.0 / 3.0);
    if (a < b) {
        blend = m * 0.5;
        return a - s;
    }
    blend = 1.0 - m * 0.5;
    return b - s;
}

float evalGroupSdfOnly(vec2 localPx) {
    float d = 1e6;
    float k = max(mergeK, 0.5);
    float dummy = 0.0;

    if (shape0.z > 0.5 && shape0.w > 0.5) {
        d = sdSquircleBox(localPx - shape0.xy, shape0.zw, radii.x);
    }
    if (shape1.z > 0.5 && shape1.w > 0.5) {
        float d1 = sdSquircleBox(localPx - shape1.xy, shape1.zw, radii.y);
        d = (d > 1e5) ? d1 : sminCubic(d, d1, k, dummy);
    }
    if (shape2.z > 0.5 && shape2.w > 0.5) {
        float d2 = sdSquircleBox(localPx - shape2.xy, shape2.zw, radii.z);
        d = (d > 1e5) ? d2 : sminCubic(d, d2, k, dummy);
    }
    if (shape3.z > 0.5 && shape3.w > 0.5) {
        float d3 = sdSquircleBox(localPx - shape3.xy, shape3.zw, radii.w);
        d = (d > 1e5) ? d3 : sminCubic(d, d3, k, dummy);
    }
    return d;
}

float evalGroupSdfMeta(vec2 localPx, out float outAccent, out float outMinHalf) {
    float d = 1e6;
    float k = max(mergeK, 0.5);
    outAccent = 0.0;
    outMinHalf = 18.0;
    float blend = 0.0;

    if (shape0.z > 0.5 && shape0.w > 0.5) {
        d = sdSquircleBox(localPx - shape0.xy, shape0.zw, radii.x);
        outAccent = accentWeights.x;
        outMinHalf = min(shape0.z, shape0.w);
    }
    if (shape1.z > 0.5 && shape1.w > 0.5) {
        float d1 = sdSquircleBox(localPx - shape1.xy, shape1.zw, radii.y);
        float mh1 = min(shape1.z, shape1.w);
        if (d > 1e5) {
            d = d1;
            outAccent = accentWeights.y;
            outMinHalf = mh1;
        } else {
            d = sminCubic(d, d1, k, blend);
            outAccent = mix(outAccent, accentWeights.y, blend);
            outMinHalf = mix(outMinHalf, mh1, blend);
        }
    }
    if (shape2.z > 0.5 && shape2.w > 0.5) {
        float d2 = sdSquircleBox(localPx - shape2.xy, shape2.zw, radii.z);
        float mh2 = min(shape2.z, shape2.w);
        if (d > 1e5) {
            d = d2;
            outAccent = accentWeights.z;
            outMinHalf = mh2;
        } else {
            d = sminCubic(d, d2, k, blend);
            outAccent = mix(outAccent, accentWeights.z, blend);
            outMinHalf = mix(outMinHalf, mh2, blend);
        }
    }
    if (shape3.z > 0.5 && shape3.w > 0.5) {
        float d3 = sdSquircleBox(localPx - shape3.xy, shape3.zw, radii.w);
        float mh3 = min(shape3.z, shape3.w);
        if (d > 1e5) {
            d = d3;
            outAccent = accentWeights.w;
            outMinHalf = mh3;
        } else {
            d = sminCubic(d, d3, k, blend);
            outAccent = mix(outAccent, accentWeights.w, blend);
            outMinHalf = mix(outMinHalf, mh3, blend);
        }
    }
    return d;
}

// The bold glass keeps the light and the dark of what is behind it in a range where the labels stay readable.
// It is a curve and not a layer of paint over the picture, so the colors stay, and black does not turn grey.
// The rim, where no label is, stays clear (clearness: 1 at the edge, 0 inside).
vec3 toneMapBackdrop(vec3 bg, float darkMode, float clearness) {
    float luma = max(dot(bg, LUMA_WEIGHTS), 1e-4);
    float darkest = mix(toneRange.x, (darkMode > 0.5) ? toneRange.x : 0.22, clearness);
    float brightest = mix(toneRange.y, (darkMode > 0.5) ? 0.74 : 1.0, clearness);
    float mapped = darkest + (brightest - darkest) * ((darkMode > 0.5) ? pow(luma, 0.82) : luma);
    // Colors are scaled where there is light to scale, and lifted where it is too dark for that
    vec3 scaled = bg * min(mapped / luma, 1.0);
    return clamp(scaled + vec3(mapped - dot(scaled, LUMA_WEIGHTS)), 0.0, 1.0);
}

// How far (in logical px) the bold lens looks inwards at the depth u (0: edge, 1: end of the bevel).
// The slope never reaches 1 px per px, so the picture is stretched towards the edge but never folded:
// nothing can be seen twice.
float lensReach(float u, float bevel) {
    float om = 1.0 - u;
    return bevel * 0.42 * om * om * sqrt(sqrt(om));
}

vec4 evalDualShadow(vec2 localPx) {
    vec4 outShadow = vec4(0.0);

    float ambBlur = shadowParams.y;
    if (ambientColor.a > 0.001 && ambBlur > 0.5) {
        float da = evalGroupSdfOnly(localPx - vec2(0.0, shadowParams.x));
        if (da < ambBlur) {
            float sigmaA = max(ambBlur * 0.40, 0.5);
            float fallA = (1.0 / (1.0 + exp(clamp(1.702 * da / sigmaA, -12.0, 12.0))))
                          * (1.0 - smoothstep(ambBlur * 0.72, ambBlur, da));
            outShadow = ambientColor * fallA;
        }
    }

    float conBlur = shadowParams.w;
    if (contactColor.a > 0.001 && conBlur > 0.5) {
        float dc = evalGroupSdfOnly(localPx - vec2(0.0, shadowParams.z));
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

vec3 applyAdaptiveGlassBody(vec3 bg, vec2 glassUv, float localLuma, float accentWeight, float clearness) {
    float darkMode = adaptParams.w;

    float bgLuma = dot(bg, LUMA_WEIGHTS);
    vec3 vibrantBg = clamp(mix(vec3(bgLuma), bg, clarityParams.z), 0.0, 1.0);

    if (darkMode > 0.5) {
        float darkBackdropMask = (1.0 - smoothstep(0.05, 0.45, bgLuma))
                                 * (1.0 - smoothstep(0.25, 0.70, localLuma));
        vibrantBg = clamp(vibrantBg + vec3(clarityParams.w * darkBackdropMask), 0.0, 1.0);
    }

    vec4 tint = mix(tintTop, tintBottom, clamp(glassUv.y, 0.0, 1.0));
    float baseAlpha = clamp(tint.a, 0.0, 1.0);
    vec3 tintRgb = (baseAlpha > 0.001) ? clamp(tint.rgb / baseAlpha, 0.0, 1.0) : vec3(0.0);

    vec3 effectiveTintRgb = tintRgb;
    float effectiveAlpha = baseAlpha;

    if (darkMode > 0.5) {
        float paperFactor = smoothstep(0.22, 0.85, localLuma);
        effectiveAlpha = mix(baseAlpha, max(baseAlpha, adaptParams.x), paperFactor);
        effectiveTintRgb = mix(tintRgb, vec3(0.105, 0.114, 0.145), paperFactor * 0.48);
    } else {
        float darkUnderLight = 1.0 - smoothstep(0.15, 0.52, localLuma);
        effectiveAlpha = mix(baseAlpha, max(baseAlpha, adaptParams.x), darkUnderLight);
        float pureWhiteFactor = smoothstep(0.92, 0.99, localLuma);
        effectiveTintRgb = mix(tintRgb, vec3(0.945, 0.955, 0.980), pureWhiteFactor * 0.24);
        effectiveAlpha = clamp(effectiveAlpha + adaptParams.y * pureWhiteFactor, 0.0, 0.92);
    }

    vec3 color = mix(vibrantBg, effectiveTintRgb, effectiveAlpha);

    float bold = adaptParams.z;
    if (bold > 0.001) {
        // Near white, the vibrancy would turn the faint color of the canvas into a blue sheet
        vec3 toned = toneMapBackdrop((darkMode > 0.5) ? vibrantBg : mix(bg, vibrantBg, 0.30), darkMode, clearness);
        // The glass has a color of its own, the same over paper and over the canvas
        toned *= mix((darkMode > 0.5) ? vec3(0.925, 0.972, 1.085) : vec3(0.994, 0.998, 1.004), vec3(1.0), clearness * 0.7);
        color = mix(color, toned, bold);
    }

    float aw = clamp(accentWeight, 0.0, 1.0);
    if (accentTint.a > 0.001 && aw > 0.001) {
        vec4 scaledAccent = accentTint * aw;
        color = scaledAccent.rgb + color * (1.0 - scaledAccent.a);
    }

    return color;
}

void main() {
    if (qt_Opacity <= 0.001) {
        fragColor = vec4(0.0);
        return;
    }

    vec2 safeSize = max(itemSize, vec2(1.0));
    vec2 quadSize = safeSize + shadowPad.zw;
    vec2 localPx = qt_TexCoord0 * quadSize - shadowPad.xy;

    float accentW = 0.0;
    float minHalf = 18.0;
    float d = evalGroupSdfMeta(localPx, accentW, minHalf);
    if (d > 1e5) {
        fragColor = vec4(0.0);
        return;
    }

    float aaBase = 0.65 / max(dpr, 1.0);

    // Outer shadow halo fast-path
    if (d > aaBase) {
        fragColor = evalDualShadow(localPx) * qt_Opacity;
        return;
    }

    vec2 glassUv = localPx / safeSize;
    vec2 baseUv = uvRect.xy + glassUv * uvRect.zw;
    float depthInside = max(-d, 0.0);
    float safeBevel = clamp(min(bevelWidth, minHalf * mix(0.44, 0.66, adaptParams.z)), 1.0, max(minHalf * 0.85, 1.0));

    vec2 lumaUv = clamp(baseUv, vec2(0.005), vec2(0.995));
    float localLuma = dot(textureLod(source, lumaUv, 3.0).rgb, LUMA_WEIGHTS);
    vec2 clampedBase = clamp(baseUv, vec2(0.002), vec2(0.998));
    float darkMode = adaptParams.w;
    float interiorLod = mix(0.45, 1.45, clamp(clarityParams.x, 0.0, 1.0));

    // Flat interior fast-path (100% band-limited blurredTex mip hierarchy: zero scroll shimmer)
    if (depthInside >= safeBevel) {
        vec3 bg = textureLod(source, clampedBase, interiorLod).rgb;

        vec3 color = applyAdaptiveGlassBody(bg, glassUv, localLuma, accentW, 0.0);

        float flatSpec = (darkMode > 0.5) ? 0.007 : 0.010;
        color = 1.0 - (1.0 - color) * (1.0 - vec3(flatSpec));

        if (hoverLift > 0.001 && hoverPos.x >= 0.0) {
            vec2 pxFromPtr = (glassUv - hoverPos) * safeSize;
            float pressBloom = clamp((hoverLift - 1.0) / 0.55, 0.0, 1.0);
            float spotRadius = clamp(minHalf * 2.0 * mix(1.40, 1.85, pressBloom), 48.0, 165.0);
            float surfaceGlow = min(hoverLift, 1.0) * exp(-dot(pxFromPtr, pxFromPtr) / (spotRadius * spotRadius));
            float pressSpot = pressBloom * exp(-dot(pxFromPtr, pxFromPtr) / (spotRadius * spotRadius * 0.72));
            float glowGain = (darkMode > 0.5) ? 0.11 : 0.20;
            float pressGain = (darkMode > 0.5) ? 0.22 : 0.34;
            vec3 glowLight = vec3(0.97, 0.985, 1.0) * (surfaceGlow * glowGain + pressSpot * pressGain);
            color = 1.0 - (1.0 - color) * (1.0 - clamp(glowLight, 0.0, 1.0));
        }

        color = clamp(color, 0.0, 1.0);
        fragColor = vec4(color, 1.0) * qt_Opacity;
        return;
    }

    // Exact central-difference gradient across curved corners AND smooth-min liquid bridges
    float eps = 0.5;
    float gx = evalGroupSdfOnly(localPx + vec2(eps, 0.0)) - evalGroupSdfOnly(localPx - vec2(eps, 0.0));
    float gy = evalGroupSdfOnly(localPx + vec2(0.0, eps)) - evalGroupSdfOnly(localPx - vec2(0.0, eps));
    vec2 grad = vec2(gx, gy) / (2.0 * eps);
    float gradLen = max(length(grad), 1e-4);
    vec2 normal2D = grad / gradLen;

    float aa = aaBase * gradLen;
    float shapeAlpha = 1.0 - smoothstep(-aa, aa, d);
    if (shapeAlpha <= 0.001) {
        fragColor = evalDualShadow(localPx) * qt_Opacity;
        return;
    }

    float edgeDist = d / mix(1.0, gradLen, smoothstep(-5.0, -1.0, d));

    float u = clamp(depthInside / safeBevel, 0.0, 1.0);
    float om = 1.0 - u;
    float om2 = om * om;
    float om4 = om2 * om2;
    float h = sqrt(sqrt(max(1.0 - om4, 1e-5)));
    float dhDu = clamp((om2 * om) / max(h * h * h, 0.12), 0.0, 2.8);

    float bevelHeightRatio = lensParams.x;
    float baseThickness = lensParams.y;
    float ior = max(lensParams.z, 1.01);
    float dispScale = lensParams.w;

    vec3 N = normalize(vec3(normal2D * (bevelHeightRatio * dhDu), 1.0));
    vec3 T = refract(vec3(0.0, 0.0, -1.0), N, 1.0 / ior);
    float glassHeight = baseThickness + (safeBevel * bevelHeightRatio) * h;
    vec2 dispPx = T.xy * (glassHeight / max(-T.z, 0.30));
    vec2 uvPerPx = uvRect.zw / safeSize;
    float bold = adaptParams.z;
    dispPx = mix(dispPx, -normal2D * lensReach(u, safeBevel), bold);
    vec2 dispUv = dispPx * uvPerPx;

    float slopeNorm = clamp(dhDu / 2.8, 0.0, 1.0);
    float rawEdgeWeight = clamp((clarityParams.y - 0.72) * 1.6, 0.0, 0.42);
    float edgeLod = mix(1.05, 1.55, slopeNorm);

    vec2 uvG = clamp(baseUv + dispUv, vec2(0.002), vec2(0.998));
    vec3 refractedBlur;
    if (dispScale > 0.0005) {
        vec2 uvR = clamp(baseUv + dispUv * (1.0 - dispScale), vec2(0.002), vec2(0.998));
        vec2 uvB = clamp(baseUv + dispUv * (1.0 + dispScale), vec2(0.002), vec2(0.998));
        refractedBlur.r = textureLod(source, uvR, 0.0).r;
        refractedBlur.g = textureLod(source, uvG, 0.0).g;
        refractedBlur.b = textureLod(source, uvB, 0.0).b;
    } else {
        refractedBlur = textureLod(source, uvG, 0.0).rgb;
    }

    vec3 refractedEdge = refractedBlur;
    if (rawEdgeWeight > 0.01) {
        vec3 rawSample = textureLod(rawSource, uvG, edgeLod).rgb;
        refractedEdge = mix(refractedBlur, rawSample, rawEdgeWeight);
    }

    vec3 interiorBg = textureLod(source, clampedBase, interiorLod).rgb;
    vec3 bevelBg = mix(interiorBg, refractedEdge, clarityParams.y);
    vec3 bg = mix(bevelBg, interiorBg, smoothstep(0.18, 0.94, u));
    if (bold > 0.001) {
        // The rim is clear glass: the picture in it is sharp, and split a little into its colors
        vec3 clear;
        clear.r = textureLod(rawSource, clamp(baseUv + dispUv * (1.0 - dispScale), vec2(0.002), vec2(0.998)), 0.0).r;
        clear.g = textureLod(rawSource, uvG, 0.0).g;
        clear.b = textureLod(rawSource, clamp(baseUv + dispUv * (1.0 + dispScale), vec2(0.002), vec2(0.998)), 0.0).b;
        vec3 boldBg = mix(mix(refractedBlur, clear, 0.86 * toneRange.z), interiorBg, smoothstep(0.30, 1.0, u));
        bg = mix(bg, boldBg, bold);
    }

    // The clear rim ends well before the end of the bevel, so that it is a line of light and not a frame
    float rimClearness = 1.0 - smoothstep(0.0, 0.62, u);
    rimClearness *= rimClearness * toneRange.z;
    vec3 color = applyAdaptiveGlassBody(bg, glassUv, localLuma, accentW, rimClearness);

    float pureWhiteFactor = (darkMode > 0.5) ? 0.0 : smoothstep(0.92, 0.99, localLuma);

    float oneMinusNz = clamp(1.0 - N.z, 0.0, 1.0);
    float om2f = oneMinusNz * oneMinusNz;
    float fresnel = 0.04 + 0.96 * (om2f * om2f * oneMinusNz);
    float excessFresnel = fresnel - 0.04;
    float bevelFresnel = clamp(excessFresnel * 1.15 + oneMinusNz * 0.22, 0.0, 1.0);

    float align1 = max(dot(normal2D, LIGHT_DIR_TOP), 0.0);
    float align2 = max(dot(normal2D, LIGHT_DIR_BOT), 0.0);
    float spec1 = pow(max(align1, 1e-4), 3.0);
    float spec2 = pow(max(align2, 1e-4), 3.0) * 0.55;
    float dualSpec = clamp(0.06 + (spec1 + spec2) * mix(1.0, 1.60, adaptParams.z), 0.0, 1.70);

    float specTopA = specularTopColor.a;
    vec3 specTopRgb = (specTopA > 0.001) ? clamp(specularTopColor.rgb / specTopA, 0.0, 1.0) : vec3(1.0);
    float specBotA = specularBotColor.a;
    vec3 specBotRgb = (specBotA > 0.001) ? clamp(specularBotColor.rgb / specBotA, 0.0, 1.0) : specTopRgb;
    float primaryMix = clamp(spec1 / max(spec1 + spec2, 0.001), 0.0, 1.0);
    vec3 specRgb = mix(specBotRgb, specTopRgb, primaryMix);
    float backdropPeak = max(max(refractedBlur.r, refractedBlur.g), max(refractedBlur.b, 0.08));
    specRgb = mix(specRgb, specRgb * mix(vec3(1.0), refractedBlur / backdropPeak, 0.55), bold);

    float innerRimMask = smoothstep(-1.45, -0.70, edgeDist) * (1.0 - smoothstep(-0.42, 0.14, edgeDist));
    float rimGain = (darkMode > 0.5) ? (specTopA * 1.45) : (specTopA * 0.72);
    float fresnelDir = 0.25 + 0.75 * clamp(spec1 + spec2 * 0.72, 0.0, 1.0);
    float flatSpec = (darkMode > 0.5) ? 0.007 : 0.010;
    float hoverSpecBoost = 1.0 + min(hoverLift, 1.55) * 0.26;
    float specIntensity = flatSpec
                          + innerRimMask * dualSpec * rimGain * hoverSpecBoost
                          + bevelFresnel * fresnelDir * (darkMode > 0.5 ? 0.16 : 0.12) * hoverSpecBoost;
    vec3 specLight = clamp(specRgb * specIntensity, 0.0, 1.0);
    color = 1.0 - (1.0 - color) * (1.0 - specLight);

    if (hoverLift > 0.001 && hoverPos.x >= 0.0) {
        vec2 pxFromPtr = (glassUv - hoverPos) * safeSize;
        float dist2 = dot(pxFromPtr, pxFromPtr);
        float pressBloom = clamp((hoverLift - 1.0) / 0.55, 0.0, 1.0);
        float spotRadius = clamp(minHalf * 2.0 * mix(1.40, 1.85, pressBloom), 48.0, 165.0);
        float rimRadius = clamp(minHalf * 2.0 * mix(1.10, 1.55, pressBloom), 40.0, 125.0);
        float surfaceGlow = min(hoverLift, 1.0) * exp(-dist2 / (spotRadius * spotRadius));
        float pressSpot = pressBloom * exp(-dist2 / (spotRadius * spotRadius * 0.72));
        float rimProx = hoverLift * exp(-dist2 / (rimRadius * rimRadius));
        float glowGain = (darkMode > 0.5) ? 0.11 : 0.20;
        float pressGain = (darkMode > 0.5) ? 0.22 : 0.34;
        float pointerRim = rimProx * (innerRimMask * 0.65 + bevelFresnel * 0.38);
        vec3 ptrLight = vec3(0.97, 0.985, 1.0)
                        * (surfaceGlow * glowGain + pressSpot * pressGain
                           + pointerRim * (darkMode > 0.5 ? 0.75 : 0.62));
        color = 1.0 - (1.0 - color) * (1.0 - clamp(ptrLight, 0.0, 1.0));
    }

    float outerRimMask = smoothstep(-0.36, 0.14, edgeDist);
    outerRimMask *= mix(1.0, (darkMode > 0.5) ? 0.22 + 0.95 * clamp(spec1 + spec2, 0.0, 1.0) : 1.0, bold);
    vec3 outerRgb = (outerBorderColor.a > 0.001)
                    ? clamp(outerBorderColor.rgb / outerBorderColor.a, 0.0, 1.0)
                    : vec3(0.0);
    if (darkMode > 0.5) {
        float lumRimAlpha = clamp(outerBorderColor.a * outerRimMask, 0.0, 0.45);
        color = 1.0 - (1.0 - color) * (1.0 - outerRgb * lumRimAlpha);
    } else {
        float outerBoost = 1.0 + pureWhiteFactor * 0.55;
        float outerAlpha = clamp(outerBorderColor.a * outerRimMask * outerBoost, 0.0, 0.22);
        color = mix(color, outerRgb, outerAlpha);
    }

    color = clamp(color, 0.0, 1.0);
    vec4 glassPremul = vec4(color * shapeAlpha, shapeAlpha);

    if (shapeAlpha < 0.999) {
        vec4 edgeShadow = evalDualShadow(localPx);
        fragColor = (glassPremul + edgeShadow * (1.0 - shapeAlpha)) * qt_Opacity;
    } else {
        fragColor = glassPremul * qt_Opacity;
    }
}
