uniform sampler2D uTexture;
uniform float uTime;

void main()
{
    vec4 base = texture2D(uTexture, gl_TexCoord[0].xy) * gl_Color;
    vec2 p = gl_FragCoord.xy;
    float band = fract((p.x + p.y) * 0.004 - uTime * 0.55);
    float shine = smoothstep(0.0, 0.035, band) * (1.0 - smoothstep(0.035, 0.09, band));
    float pulse = 0.12 * sin(uTime * 4.0 + (p.x - p.y) * 0.01);
    vec3 color = base.rgb * (1.0 + pulse) + vec3(shine * 0.85);
    gl_FragColor = vec4(min(color, vec3(1.0)), base.a);
}
