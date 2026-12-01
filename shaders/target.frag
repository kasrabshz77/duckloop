#version 120

varying vec2 vCoord;

void main()
{
    // distance from center of disc
    float r = length(vCoord);

    vec3 col;

    // simple 3-ring bullseye (yellow center, red ring, yellow ring)
    if (r < 0.30) {
        col = vec3(1.0, 1.0, 0.0);   // inner yellow
    }
    else if (r < 0.55) {
        col = vec3(1.0, 0.0, 0.0);   // red ring
    }
    else if (r < 0.80) {
        col = vec3(1.0, 1.0, 0.0);   // outer yellow ring
    }
    else if (r < 1.00) {
        col = vec3(0.85, 0.85, 0.85);  // metal background
    }
    else {
        discard;  // outside disc
    }

    gl_FragColor = vec4(col, 1.0);
}
