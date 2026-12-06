// SPDX-License-Identifier: GPL-3.0-or-later
#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 sampleRegion;
    vec2 sampleStep;
};

layout(binding = 1) uniform sampler2D source;

void main() {
    vec2 uv = sampleRegion.xy + qt_TexCoord0 * sampleRegion.zw;
    // A normalized nine-tap Gaussian, applied horizontally and then vertically.
    vec4 color = texture(source, uv) * 0.204164;
    color += (texture(source, uv - sampleStep) + texture(source, uv + sampleStep)) * 0.180174;
    color += (texture(source, uv - 2.0 * sampleStep) + texture(source, uv + 2.0 * sampleStep)) * 0.123832;
    color += (texture(source, uv - 3.0 * sampleStep) + texture(source, uv + 3.0 * sampleStep)) * 0.066282;
    color += (texture(source, uv - 4.0 * sampleStep) + texture(source, uv + 4.0 * sampleStep)) * 0.027630;
    fragColor = color * qt_Opacity;
}
