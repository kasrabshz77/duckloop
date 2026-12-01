// shaders/ground.vert
#version 120

attribute vec3 aPos;
attribute vec2 aTexCoord;

uniform mat4 uMVP;

varying vec2 vTexCoord;

void main()
{
    gl_Position = uMVP * vec4(aPos, 1.0);
    vTexCoord   = aTexCoord;
}
