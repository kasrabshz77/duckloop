#version 120

// We’ll use the vertex’ local x,y as our bullseye coordinates
varying vec2 vCoord;

void main()
{
    vCoord      = gl_Vertex.xy;                    // local disc coords (center at 0, radius ~1)
    gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;
}
