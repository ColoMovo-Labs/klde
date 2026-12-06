// SPDX-License-Identifier: GPL-3.0-or-later
// One sample from an already blurred owned wallpaper cache. No blur, noise,
// refraction, time or capture operation occurs in this per-capsule shader.
#version 440
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;
layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 panelSize;
    vec2 atlasSize;
    vec4 region;
    float radius;
    vec4 tint;
    float tintAmount;
    float luminanceLimit;
    float darkTheme;
    vec4 rim;
    float rimAmount;
};
layout(binding = 1) uniform sampler2D source;
vec3 toLinear(vec3 c) {
    return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(vec3(0.04045), c));
}
vec3 toSrgb(vec3 c) {
    return mix(c * 12.92, 1.055 * pow(max(c, vec3(0.0)), vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), c));
}
void main() {
    vec2 point = qt_TexCoord0 * panelSize;
    vec2 halfSize = panelSize * 0.5;
    float r = clamp(radius, 0.0, min(halfSize.x, halfSize.y));
    vec2 q = abs(point - halfSize) - halfSize + r;
    float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
    float aa = max(fwidth(d), 0.001);
    float coverage = 1.0 - smoothstep(-aa * 0.5, aa * 0.5, d);
    vec2 uv = clamp((region.xy + qt_TexCoord0 * region.zw) / max(atlasSize, vec2(1.0)), vec2(0.0), vec2(1.0));
    vec3 linearSample = toLinear(texture(source, uv).rgb);
    float sampleLuma = dot(linearSample, vec3(0.2126, 0.7152, 0.0722));
    linearSample = max(vec3(0.0), mix(vec3(sampleLuma), linearSample, 1.28));
    vec3 linear = mix(linearSample, toLinear(tint.rgb), tintAmount);
    float luminance = dot(linear, vec3(0.2126, 0.7152, 0.0722));
    if (darkTheme > 0.5 && luminance > luminanceLimit)
        linear *= luminanceLimit / max(luminance, 0.0001);
    else if (darkTheme < 0.5 && luminance < luminanceLimit)
        linear = mix(linear, vec3(1.0), (luminanceLimit - luminance) / max(1.0 - luminance, 0.0001));
    vec3 color = toSrgb(linear);
    float edge = (1.0 - smoothstep(0.0, 1.1, max(-d, 0.0))) * rimAmount * mix(1.0, 0.28, qt_TexCoord0.y);
    color = mix(color, rim.rgb, edge);
    fragColor = vec4(color * coverage, coverage) * qt_Opacity;
}
