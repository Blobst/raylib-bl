#version 330

in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;
uniform float divider;
uniform float seconds;
uniform int effect;

vec3 scene(vec2 point, vec2 size)
{
    if (point.y > 248.0) {
        float depth = point.y - 248.0;
        float phase = floor(depth * 0.5) + seconds * 2.5;
        point.y = 247.5 - depth * 1.35;
        point.x += (2.0 + depth * 0.12) * (sin(phase * 0.7) + 0.55 * sin(phase * 2.7));
        vec2 uv = clamp(point, vec2(0.5), size - 0.5) / size;
        vec3 reflection = texture(texture0, vec2(uv.x, 1.0 - uv.y)).rgb;
        float light = 0.48 + 0.12 * cos(phase * 2.0);
        return mix(vec3(0.06, 0.10, 0.23), reflection, light) + vec3(0.04, 0.04, 0.09);
    }
    vec2 uv = clamp(point, vec2(0.5), size - 0.5) / size;
    return texture(texture0, vec2(uv.x, 1.0 - uv.y)).rgb;
}

float luma(vec3 rgb)
{
    return dot(rgb, vec3(0.2126, 0.7152, 0.0722));
}

void main()
{
    vec2 size = vec2(textureSize(texture0, 0));
    vec2 p = vec2(fragTexCoord.x, 1.0 - fragTexCoord.y) * size;
    vec3 color = scene(p, size);
    if (p.x >= divider) {
        if (effect == 0) {
            float value = luma(color);
            vec3 dark = vec3(0.03, 0.06, 0.23);
            vec3 middle = vec3(0.12, 0.38, 0.80);
            vec3 light = vec3(0.56, 1.0, 0.94);
            color = mix(dark, middle, smoothstep(0.06, 0.55, value));
            color = mix(color, light, smoothstep(0.55, 0.96, value));
        } else if (effect == 1) {
            color = scene(floor(p / 8.0) * 8.0 + 4.0, size);
        } else if (effect == 2) {
            vec2 offset = vec2(12.0 * sin(p.y * 0.08 - seconds * 3.0), 0.0);
            color = scene(p + offset, size);
            color.r = scene(p + 1.6 * offset, size).r;
            color.b = scene(p + 0.4 * offset, size).b;
        } else {
            float x = luma(scene(p + vec2(1, 0), size)) - luma(scene(p - vec2(1, 0), size));
            float y = luma(scene(p + vec2(0, 1), size)) - luma(scene(p - vec2(0, 1), size));
            float edge = smoothstep(0.06, 0.32, length(vec2(x, y)));
            color = mix(vec3(0.06, 0.07, 0.17), vec3(0.40, 0.98, 0.83), edge);
        }
    }
    finalColor = vec4(color, 1.0);
}
