// ===============================
// QuadMesh.cpp
// ===============================


#include "QuadMesh.h"
#include "Vectors.h"


#include <cmath>
#include <algorithm>
#include <cassert>
#include <GL/glew.h>
#include <vector>


// ===============================
// Helpers
// ===============================


static inline Vector3 cross(const Vector3& a, const Vector3& b) {
   return Vector3(
       a.y * b.z - a.z * b.y,
       a.z * b.x - a.x * b.z,
       a.x * b.y - a.y * b.x
   );
}
static inline float dot(const Vector3& a, const Vector3& b) {
   return a.x*b.x + a.y*b.y + a.z*b.z;
}
static inline Vector3 normalize(const Vector3& v) {
   float d = std::sqrt(std::max(1e-12f, dot(v,v)));
   return Vector3(v.x/d, v.y/d, v.z/d);
}


// ===============================
// QuadMesh ctor/dtor utilities
// ===============================


QuadMesh::QuadMesh(int maxMeshSize_, float meshDim_)
: maxMeshSize(maxMeshSize_)
, minMeshSize(2)
, meshDim(meshDim_)
, numVertices(0)
, vertices(nullptr)
, numQuads(0)
, quads(nullptr)
, numFacesDrawn(0)
, vao(0)
{
   vbos[0] = vbos[1] = vbos[2] = 0;


   // Default material
   mat_ambient [0]=0.1f;  mat_ambient [1]=0.1f;  mat_ambient [2]=0.1f;  mat_ambient [3]=1.0f;
   mat_diffuse [0]=0.4f;  mat_diffuse [1]=0.8f;  mat_diffuse [2]=0.4f;  mat_diffuse [3]=1.0f;
   mat_specular[0]=0.04f; mat_specular[1]=0.04f; mat_specular[2]=0.04f; mat_specular[3]=1.0f;
   mat_shininess[0]=16.0f;
}


bool QuadMesh::CreateMemory()
{
   FreeMemory(); // clear previous CPU/GPU memory
   return true;
}


void QuadMesh::FreeMemory()
{
   // CPU-side
   delete [] vertices; vertices = nullptr;
   delete [] quads;    quads    = nullptr;
   numVertices = 0;
   numQuads    = 0;


   verticesVBO.clear();
   normalsVBO.clear();
   indices.clear();


   // GPU-side
   if (vbos[2]) { glDeleteBuffers(1, &vbos[2]); vbos[2] = 0; }
   if (vbos[1]) { glDeleteBuffers(1, &vbos[1]); vbos[1] = 0; }
   if (vbos[0]) { glDeleteBuffers(1, &vbos[0]); vbos[0] = 0; }
   if (vao)     { glDeleteVertexArrays(1, &vao); vao = 0; } // not used in this path
}


void QuadMesh::SetMaterial(Vector3 ambient, Vector3 diffuse, Vector3 specular, double shininess)
{
   mat_ambient [0]=ambient.x;  mat_ambient [1]=ambient.y;  mat_ambient [2]=ambient.z;  mat_ambient [3]=1.0f;
   mat_diffuse [0]=diffuse.x;  mat_diffuse [1]=diffuse.y;  mat_diffuse [2]=diffuse.z;  mat_diffuse [3]=1.0f;
   mat_specular[0]=specular.x; mat_specular[1]=specular.y; mat_specular[2]=specular.z; mat_specular[3]=1.0f;
   mat_shininess[0]=(GLfloat)shininess;
}


// ===============================
// Building the grid
// ===============================


void QuadMesh::addVertex(float x, float y, float z)
{
   verticesVBO.push_back(x);
   verticesVBO.push_back(y);
   verticesVBO.push_back(z);
}
void QuadMesh::addNormal(float nx, float ny, float nz)
{
   normalsVBO.push_back(nx);
   normalsVBO.push_back(ny);
   normalsVBO.push_back(nz);
}
void QuadMesh::addIndices(unsigned int i1, unsigned int i2, unsigned int i3, unsigned int i4)
{
   indices.push_back(i1);
   indices.push_back(i2);
   indices.push_back(i3);
   indices.push_back(i4);
}


bool QuadMesh::InitMesh(int meshSize, Vector3 origin, double meshLength, double meshWidth,
                       Vector3 dir1, Vector3 dir2)
{
   // Clamp mesh size
   meshSize = std::max(minMeshSize, std::min(meshSize, maxMeshSize));


   // Grid dims
   const int quadsX = meshSize;
   const int quadsZ = meshSize;
   const int vertsX = quadsX + 1;
   const int vertsZ = quadsZ + 1;


   const float stepX = (float)(meshLength / quadsX);
   const float stepZ = (float)(meshWidth  / quadsZ);


   CreateMemory();


   numVertices = vertsX * vertsZ;
   numQuads    = quadsX * quadsZ;


   vertices = new MeshVertex[numVertices];
   quads    = new MeshQuad[numQuads];


   verticesVBO.reserve(numVertices * 3);
   normalsVBO.reserve(numVertices * 3);
   indices.reserve(numQuads * 4);


   // Build vertex grid
   int idx = 0;
   for (int z = 0; z < vertsZ; ++z) {
       for (int x = 0; x < vertsX; ++x) {
           Vector3 pos = origin + dir1 * (x * stepX) + dir2 * (z * stepZ);
           vertices[idx].position = pos;
           vertices[idx].normal   = Vector3(0,1,0); // flat +Y normals


           addVertex(pos.x, pos.y, pos.z);
           addNormal(0.f, 1.f, 0.f);
           ++idx;
       }
   }


   // Quads (as 4 indices) + pointers
   int q = 0;
   for (int z = 0; z < quadsZ; ++z) {
       for (int x = 0; x < quadsX; ++x) {
           int i0 =  z    * vertsX +  x;
           int i1 =  z    * vertsX + (x+1);
           int i2 = (z+1) * vertsX + (x+1);
           int i3 = (z+1) * vertsX +  x;


           quads[q].vertices[0] = &vertices[i0];
           quads[q].vertices[1] = &vertices[i1];
           quads[q].vertices[2] = &vertices[i2];
           quads[q].vertices[3] = &vertices[i3];


           addIndices(i0, i1, i2, i3);
           ++q;
       }
   }


   numFacesDrawn = numQuads;
   return true;
}


void QuadMesh::ComputeNormals()
{
   // zero
   for (int i = 0; i < numVertices; ++i) vertices[i].normal = Vector3(0,0,0);


   // accumulate
   for (int q = 0; q < numQuads; ++q) {
       MeshVertex* v0 = quads[q].vertices[0];
       MeshVertex* v1 = quads[q].vertices[1];
       MeshVertex* v2 = quads[q].vertices[2];
       MeshVertex* v3 = quads[q].vertices[3];


       Vector3 e01 = v1->position - v0->position;
       Vector3 e03 = v3->position - v0->position;


       Vector3 n0 = cross(e01, v2->position - v0->position);
       Vector3 n1 = cross(v2->position - v0->position, e03);
       Vector3 n  = normalize(n0 + n1);


       v0->normal = v0->normal + n;
       v1->normal = v1->normal + n;
       v2->normal = v2->normal + n;
       v3->normal = v3->normal + n;
   }


   // write back to flat array (for VBO path)
   normalsVBO.clear(); normalsVBO.reserve(numVertices * 3);
   for (int i = 0; i < numVertices; ++i) {
       vertices[i].normal = normalize(vertices[i].normal);
       normalsVBO.push_back(vertices[i].normal.x);
       normalsVBO.push_back(vertices[i].normal.y);
       normalsVBO.push_back(vertices[i].normal.z);
   }
}


// ===============================
// Immediate Mode draw (legacy)
// ===============================


void QuadMesh::DrawMesh(int /*meshSize*/)
{
   glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   mat_ambient);
   glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   mat_diffuse);
   glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  mat_specular);
   glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, mat_shininess);


   glBegin(GL_QUADS);
   for (int q = 0; q < numQuads; ++q) {
       for (int i = 0; i < 4; ++i) {
           const MeshVertex* v = quads[q].vertices[i];
           glNormal3f(v->normal.x, v->normal.y, v->normal.z);
           glVertex3f(v->position.x, v->position.y, v->position.z);
       }
   }
   glEnd();
}


// -------------------------------------------------
// Textured draw: tile a texture across the mesh
// -------------------------------------------------
void QuadMesh::DrawMeshTexturedTiled(float repeatU, float repeatV)
{
   if (!vertices || numVertices == 0 || !quads || numQuads == 0)
       return;


   // Find X/Z bounds so we can normalize to [0,1]
   float minX = vertices[0].position.x;
   float maxX = vertices[0].position.x;
   float minZ = vertices[0].position.z;
   float maxZ = vertices[0].position.z;


   for (int i = 1; i < numVertices; ++i) {
       const Vector3& p = vertices[i].position;
       if (p.x < minX) minX = p.x;
       if (p.x > maxX) maxX = p.x;
       if (p.z < minZ) minZ = p.z;
       if (p.z > maxZ) maxZ = p.z;
   }


   float invDx = (maxX > minX) ? 1.0f / (maxX - minX) : 1.0f;
   float invDz = (maxZ > minZ) ? 1.0f / (maxZ - minZ) : 1.0f;


   glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   mat_ambient);
   glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   mat_diffuse);
   glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  mat_specular);
   glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, mat_shininess);


   glBegin(GL_QUADS);
   for (int q = 0; q < numQuads; ++q) {
       for (int i = 0; i < 4; ++i) {
           const MeshVertex* v = quads[q].vertices[i];
           const Vector3& p = v->position;


           float u = ((p.x - minX) * invDx) * repeatU;
           float vTex = ((p.z - minZ) * invDz) * repeatV;


           glNormal3f(v->normal.x, v->normal.y, v->normal.z);
           glTexCoord2f(u, vTex);
           glVertex3f(p.x, p.y, p.z);
       }
   }
   glEnd();
}


// ===============================
// VBO path (no VAO; mac-safe)
// ===============================


static GLsizei s_indexCount = 0;


void QuadMesh::CreateMeshVBO(int /*meshSize*/, GLint /*attribVertexPosition*/, GLint /*attribVertexNormal*/)
{
   // Clean previous GPU objects
   if (vbos[2]) { glDeleteBuffers(1, &vbos[2]); vbos[2] = 0; }
   if (vbos[1]) { glDeleteBuffers(1, &vbos[1]); vbos[1] = 0; }
   if (vbos[0]) { glDeleteBuffers(1, &vbos[0]); vbos[0] = 0; }
   if (vao)     { glDeleteVertexArrays(1, &vao); vao = 0; } // not used here


   // Build triangle index buffer from quads
   std::vector<unsigned int> triIdx;
   if ((indices.size() % 4) == 0) {
       triIdx.reserve((indices.size()/4) * 6);
       for (size_t q = 0; q + 3 < indices.size(); q += 4) {
           unsigned int i0 = indices[q+0];
           unsigned int i1 = indices[q+1];
           unsigned int i2 = indices[q+2];
           unsigned int i3 = indices[q+3];
           triIdx.push_back(i0); triIdx.push_back(i1); triIdx.push_back(i2);
           triIdx.push_back(i0); triIdx.push_back(i2); triIdx.push_back(i3);
       }
   } else {
       triIdx = indices; // already triangles
   }


   s_indexCount = (GLsizei)triIdx.size();
   if (verticesVBO.empty() || normalsVBO.size() != verticesVBO.size() || s_indexCount == 0) return;


   glGenBuffers(3, vbos);


   // Positions
   glBindBuffer(GL_ARRAY_BUFFER, vbos[0]);
   glBufferData(GL_ARRAY_BUFFER,
                sizeof(float) * verticesVBO.size(),
                verticesVBO.data(),
                GL_STATIC_DRAW);


   // Normals
   glBindBuffer(GL_ARRAY_BUFFER, vbos[1]);
   glBufferData(GL_ARRAY_BUFFER,
                sizeof(float) * normalsVBO.size(),
                normalsVBO.data(),
                GL_STATIC_DRAW);


   // Indices
   glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbos[2]);
   glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                sizeof(unsigned int) * triIdx.size(),
                triIdx.data(),
                GL_STATIC_DRAW);


   // Unbind
   glBindBuffer(GL_ARRAY_BUFFER, 0);
   glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}


void QuadMesh::DrawMeshVBO(int /*meshSize*/)
{
  if (!vbos[0] || !vbos[1] || !vbos[2] || s_indexCount == 0) return;


  // Isolate state so outside draws can’t override us
  glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT);


  // We want materials to control color (not previous glColor/glColorMaterial or color arrays)
  glDisable(GL_COLOR_MATERIAL);
  glDisableClientState(GL_COLOR_ARRAY);


  glEnable(GL_LIGHTING);
  glEnable(GL_LIGHT0);


  // Our green material
  glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   mat_ambient);
  glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   mat_diffuse);
  glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  mat_specular);
  glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, mat_shininess);


  glEnableClientState(GL_VERTEX_ARRAY);
  glEnableClientState(GL_NORMAL_ARRAY);


  glBindBuffer(GL_ARRAY_BUFFER, vbos[0]);  // positions
  glVertexPointer(3, GL_FLOAT, 0, (void*)0);


  glBindBuffer(GL_ARRAY_BUFFER, vbos[1]);  // normals
  glNormalPointer(GL_FLOAT, 0, (void*)0);


  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbos[2]);
  glDrawElements(GL_TRIANGLES, s_indexCount, GL_UNSIGNED_INT, (const void*)0);


  // Cleanup
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glDisableClientState(GL_NORMAL_ARRAY);
  glDisableClientState(GL_VERTEX_ARRAY);


  glPopAttrib();
}


void QuadMesh::drawVBO(int meshSize) {
   this->DrawMeshVBO(meshSize);  // forward to your existing VBO draw
}



