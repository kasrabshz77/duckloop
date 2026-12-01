#version 120

varying vec2 vUV;

void main()
{
    gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;

    // Use incoming texture coordinates as [0,1] UV
    vUV = gl_MultiTexCoord0.xy;
}
