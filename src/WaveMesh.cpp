#include "WaveMesh.h"
#include <cmath>

WaveMesh::~WaveMesh() {
    if (vboPos) glDeleteBuffers(1, &vboPos);
    if (vboNrm) glDeleteBuffers(1, &vboNrm);
    if (vao)    glDeleteVertexArrays(1, &vao);
}

void WaveMesh::build(int samples,
                     float x0, float x1,
                     float boothOriginY,
                     float halfRise,
                     float sineAmp,
                     float sineWaves,
                     float contactDrop,
                     float bandH,
                     float zNear, float zFar)
{
    pos.clear(); nrm.clear();
    pos.reserve((samples+1)*2*3);
    nrm.reserve((samples+1)*2*3);

    // Build a single triangle strip: for each x, push top then bottom
    for (int i = 0; i <= samples; ++i) {
        float t = (float)i / samples;       // 0..1 across opening
        float x = x0 + t * (x1 - x0);

        // Map to TOP-run param sTop ∈ [0,1] so shape matches duck path
        float sTop   = t;
        float yCurve = halfRise + sineAmp *
                       std::sinf(2.0f * (float)M_PI * (sineWaves * sTop));
        float y = boothOriginY + yCurve - contactDrop;

        // Approximate face normal (toward the camera slightly)
        // It’s a vertical band; push a gentle +Z normal so it lights OK if needed
        const float nx = 0.0f, ny = 0.0f, nz = 1.0f;

        // Top/front edge (closer Z)
        pos.push_back(x); pos.push_back(y);          pos.push_back(zNear);
        nrm.push_back(nx); nrm.push_back(ny);        nrm.push_back(nz);

        // Bottom/back edge (farther Z)
        pos.push_back(x); pos.push_back(y - bandH);  pos.push_back(zFar);
        nrm.push_back(nx); nrm.push_back(ny);        nrm.push_back(nz);
    }
    vertexCount = (GLsizei)((samples+1) * 2);
}

void WaveMesh::upload(GLint posAttrib, GLint nrmAttrib)
{
    useAttribs = (posAttrib >= 0);
    posLoc = posAttrib;
    nrmLoc = nrmAttrib;

    if (!vboPos) glGenBuffers(1, &vboPos);
    if (!vboNrm) glGenBuffers(1, &vboNrm);
#ifdef GL_VERTEX_ARRAY_OBJECT
    if (!vao) glGenVertexArrays(1, &vao);
#endif

#ifdef GL_VERTEX_ARRAY_OBJECT
    glBindVertexArray(vao);
#endif

    glBindBuffer(GL_ARRAY_BUFFER, vboPos);
    glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat)*pos.size(), pos.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ARRAY_BUFFER, vboNrm);
    glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat)*nrm.size(), nrm.data(), GL_STATIC_DRAW);

    if (useAttribs) {
#ifdef GL_VERTEX_ARRAY_OBJECT
        glBindVertexArray(vao);
#endif
        glBindBuffer(GL_ARRAY_BUFFER, vboPos);
        glEnableVertexAttribArray(posLoc);
        glVertexAttribPointer(posLoc, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

        if (nrmLoc >= 0) {
            glBindBuffer(GL_ARRAY_BUFFER, vboNrm);
            glEnableVertexAttribArray(nrmLoc);
            glVertexAttribPointer(nrmLoc, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
        }
#ifdef GL_VERTEX_ARRAY_OBJECT
        glBindVertexArray(0);
#endif
    } else {
        // fixed-pipeline client arrays; we bind in draw()
    }

    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void WaveMesh::draw() const
{
    if (vertexCount == 0) return;

    if (useAttribs) {
#ifdef GL_VERTEX_ARRAY_OBJECT
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, vertexCount);
        glBindVertexArray(0);
#else
        // Fallback without VAO
        glBindBuffer(GL_ARRAY_BUFFER, vboPos);
        glEnableVertexAttribArray(posLoc);
        glVertexAttribPointer(posLoc, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
        if (nrmLoc >= 0) {
            glBindBuffer(GL_ARRAY_BUFFER, vboNrm);
            glEnableVertexAttribArray(nrmLoc);
            glVertexAttribPointer(nrmLoc, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
        }
        glDrawArrays(GL_TRIANGLE_STRIP, 0, vertexCount);
        if (nrmLoc >= 0) glDisableVertexAttribArray(nrmLoc);
        glDisableVertexAttribArray(posLoc);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
#endif
    } else {
        // Fixed pipeline
        glBindBuffer(GL_ARRAY_BUFFER, vboPos);
        glEnableClientState(GL_VERTEX_ARRAY);
        glVertexPointer(3, GL_FLOAT, 0, (void*)0);

        glBindBuffer(GL_ARRAY_BUFFER, vboNrm);
        glEnableClientState(GL_NORMAL_ARRAY);
        glNormalPointer(GL_FLOAT, 0, (void*)0);

        glDrawArrays(GL_TRIANGLE_STRIP, 0, vertexCount);

        glDisableClientState(GL_NORMAL_ARRAY);
        glDisableClientState(GL_VERTEX_ARRAY);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }
}




