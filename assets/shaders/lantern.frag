uniform sampler2D uTexture;
uniform float uTime;
uniform vec3 uLights[24];
uniform int uLightCount;
uniform float uDarkness;

varying vec2 vScene;

void main()
{
    vec4 base = texture2D(uTexture, gl_TexCoord[0].xy) * gl_Color;
    float light = 0.0;
    for (int i = 0; i < 24; ++i)
    {
        if (i >= uLightCount)
            break;
        float r = uLights[i].z;
        float d = distance(vScene, uLights[i].xy);
        light = max(light, 1.0 - smoothstep(r * 0.3, r, d));
    }
    float noise = fract(sin(dot(vScene + vec2(uTime), vec2(12.9898, 78.233))) * 43758.5453);
    float alpha = uDarkness * (1.0 - light) + (noise - 0.5) * 0.03;
    gl_FragColor = vec4(base.rgb, clamp(alpha, 0.0, 1.0) * base.a);
}
