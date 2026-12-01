#version 120

varying vec2 vUV;

void main()
{
    // Map [0,1] → [-1,1]
    vec2 p = vUV * 2.0 - 1.0;
    float r = length(p);

    // Soft circular falloff
    float alpha = smoothstep(1.0, 0.0, r);     // 1 at center, 0 at edge

    vec3 color = vec3(0.1, 1.0, 0.1);          // bright green
    gl_FragColor = vec4(color, alpha);
}
