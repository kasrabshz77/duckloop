// shaders/score.frag
#version 120

varying vec2 vUV;
uniform int uDigit;

// segment indices:
// 0 = top, 1 = middle, 2 = bottom,
// 3 = top-left, 4 = top-right,
// 5 = bottom-left, 6 = bottom-right
bool segOn(int s)
{
    if (uDigit == 0) return (s == 0 || s == 2 || s == 3 || s == 4 || s == 5 || s == 6);
    if (uDigit == 1) return (s == 4 || s == 6);
    if (uDigit == 2) return (s == 0 || s == 1 || s == 2 || s == 4 || s == 5);
    if (uDigit == 3) return (s == 0 || s == 1 || s == 2 || s == 4 || s == 6);
    if (uDigit == 4) return (s == 1 || s == 3 || s == 4 || s == 6);
    if (uDigit == 5) return (s == 0 || s == 1 || s == 2 || s == 3 || s == 6);
    if (uDigit == 6) return (s == 0 || s == 1 || s == 2 || s == 3 || s == 5 || s == 6);
    if (uDigit == 7) return (s == 0 || s == 4 || s == 6);
    if (uDigit == 8) return true;
    if (uDigit == 9) return (s == 0 || s == 1 || s == 2 || s == 3 || s == 4 || s == 6);
    return false;
}

bool inRect(vec2 p, vec2 mn, vec2 mx)
{
    return (p.x >= mn.x && p.x <= mx.x && p.y >= mn.y && p.y <= mx.y);
}

void main()
{
    // Inset the digit so zero reads as a numeral, not a panel border.
    vec2 uv = (vUV - vec2(0.13, 0.10)) / vec2(0.74, 0.80);
    bool lit = false;

    // segment 0: top
    if (segOn(0) && inRect(uv, vec2(0.2, 0.80), vec2(0.8, 0.95))) lit = true;
    // segment 1: middle
    if (segOn(1) && inRect(uv, vec2(0.2, 0.47), vec2(0.8, 0.63))) lit = true;
    // segment 2: bottom
    if (segOn(2) && inRect(uv, vec2(0.2, 0.05), vec2(0.8, 0.20))) lit = true;
    // segment 3: top-left
    if (segOn(3) && inRect(uv, vec2(0.05, 0.50), vec2(0.2, 0.93))) lit = true;
    // segment 4: top-right
    if (segOn(4) && inRect(uv, vec2(0.80, 0.50), vec2(0.95, 0.93))) lit = true;
    // segment 5: bottom-left
    if (segOn(5) && inRect(uv, vec2(0.05, 0.10), vec2(0.2, 0.53))) lit = true;
    // segment 6: bottom-right
    if (segOn(6) && inRect(uv, vec2(0.80, 0.10), vec2(0.95, 0.53))) lit = true;

    if (lit) {
        // bright yellow-ish segment
        gl_FragColor = vec4(1.0, 0.77, 0.30, 1.0);
    } else {
        // dark background
        gl_FragColor = vec4(0.04, 0.08, 0.13, 1.0);
    }
}
