uniform sampler2D uTexture;
uniform float uTime;

void main()
{
    vec4 base = texture2D(uTexture, gl_TexCoord[0].xy) * gl_Color;
    float pulse = 0.5 + 0.5 * sin(uTime * 30.0);
    vec3 color = mix(base.rgb, vec3(1.0, 1.0, 1.0), pulse * 0.8);
    gl_FragColor = vec4(color, base.a * (0.45 + 0.55 * pulse));
}
