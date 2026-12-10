uniform sampler2D uTexture;
uniform float uTime;
varying vec2 vWorld;

float caustic(vec2 p, float t)
{
    float v = sin(p.x * 1.1 + t * 1.3 + sin(p.y * 0.9 + t));
    v += sin(p.y * 1.3 - t * 1.1 + sin(p.x * 0.7 - t * 0.8));
    v += sin((p.x + p.y) * 0.8 + t * 1.7);
    return pow(max(0.0, 1.0 - abs(v) * 0.7), 4.0);
}

void main()
{
    vec4 base = texture2D(uTexture, gl_TexCoord[0].xy) * gl_Color;
    float c = caustic(vWorld * 0.035, uTime);
    float swell = 0.06 * sin(uTime * 1.5 + vWorld.x * 0.01);
    vec3 color = base.rgb * (1.0 + swell + c * 0.9) + vec3(c * 0.15);
    gl_FragColor = vec4(min(color, vec3(1.0)), base.a * 0.92);
}
