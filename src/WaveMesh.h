#pragma once
#include <vector>
#include <GL/glew.h>

// Simple triangle-strip mesh for the top sine wave (positions + normals).
class WaveMesh {
public:
    WaveMesh() : vboPos(0), vboNrm(0), vao(0),
                 vertexCount(0), posLoc(-1), nrmLoc(-1), useAttribs(false) {}
    ~WaveMesh();

    // Build the vertex data (CPU)
    void build(int samples,
               float x0, float x1,
               float boothOriginY,
               float halfRise,
               float sineAmp,
               float sineWaves,
               float contactDrop,   // lowers band so duck rides on crest
               float bandH,         // thickness of filled band
               float zNear, float zFar);

    // Upload to VBOs (GPU). If you pass valid attribute locations (>=0),
    // it will use glVertexAttribPointer. Otherwise it will use the
    // fixed-pipeline client arrays.
    void upload(GLint posAttrib = -1, GLint nrmAttrib = -1);

    // Draw the mesh (GL_TRIANGLE_STRIP)
    void draw() const;

private:
    std::vector<GLfloat> pos;   // 3 * vertexCount
    std::vector<GLfloat> nrm;   // 3 * vertexCount

    GLuint vboPos, vboNrm, vao;
    GLsizei vertexCount;
    GLint posLoc, nrmLoc;
    bool useAttribs;
};
