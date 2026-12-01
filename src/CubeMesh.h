#pragma once

#include "Vectors.h"
#include <GL/glew.h>

class CubeMesh
{
private:
    Vector3 center;
    float tx, ty, tz;            // Translation Deltas
    float sfx, sfy, sfz;         // Scale Factors
    float angle;                 // Angle around y-axis

    GLfloat (*vertices)[3];
    GLfloat (*quadNormals)[3];
    GLubyte (*quads)[4];

    // Material properties for drawing
    float mat_ambient[4];
    float mat_specular[4];
    float mat_diffuse[4];
    float mat_shininess[1];

public:
    typedef std::pair<int, int> MaxMeshDim;

    CubeMesh();

    // Untextured cube (what you already had)
    void drawCubeMesh();

    // NEW: same cube but emits texture coordinates
    void drawCubeMeshTextured();

    void setMaterial(Vector3 ambient,
                     Vector3 diffuse,
                     Vector3 specular,
                     double shininess);
};
