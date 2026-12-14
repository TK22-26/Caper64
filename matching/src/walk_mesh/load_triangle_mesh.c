#include "geometry.h"

/* Stored coordinates and coefficients become floats in the same mesh buffer. */
#define UNPACK(member) (*(s32 *)&(member))

void load_triangle_mesh(void *data)
{
    MeshIndex *mesh = data;
    u32 i;
    Triangle *face;
    u32 base = (u32)mesh;

    mesh->triangles = (Triangle *)((u32)mesh->triangles + (u32)mesh);
    mesh->records108 = (MeshRecord108 *)((u32)mesh->records108 + (u32)mesh);
    mesh->records52 = (MeshRecord52 *)((u32)mesh->records52 + (u32)mesh);
    gWalkMeshTriangles = mesh->triangles;
    for (i = 0; i < mesh->count; i++) {
        face = &gWalkMeshTriangles[i];
        face->a.x = UNPACK(face->a.x);
        face->a.y = UNPACK(face->a.y);
        face->a.z = UNPACK(face->a.z);
        face->b.x = UNPACK(face->b.x);
        face->b.y = UNPACK(face->b.y);
        face->b.z = UNPACK(face->b.z);
        face->c.x = UNPACK(face->c.x);
        face->c.y = UNPACK(face->c.y);
        face->c.z = UNPACK(face->c.z);
        face->ab.x = UNPACK(face->ab.x) / 1048576.0f;
        face->ab.z = UNPACK(face->ab.z) / 1048576.0f;
        face->bc.x = UNPACK(face->bc.x) / 1048576.0f;
        face->bc.z = UNPACK(face->bc.z) / 1048576.0f;
        face->ca.x = UNPACK(face->ca.x) / 1048576.0f;
        face->ca.z = UNPACK(face->ca.z) / 1048576.0f;
        face->height.xScale = UNPACK(face->height.xScale) / 32768.0f;
        face->height.zScale = UNPACK(face->height.zScale) / 32768.0f;
        face->height.offset = UNPACK(face->height.offset) / 32768.0f;
        face->u.xScale = UNPACK(face->u.xScale) / 32768.0f;
        face->u.zScale = UNPACK(face->u.zScale) / 32768.0f;
        face->u.offset = UNPACK(face->u.offset) / 32768.0f;
        face->v.xScale = UNPACK(face->v.xScale) / 32768.0f;
        face->v.zScale = UNPACK(face->v.zScale) / 32768.0f;
        face->v.offset = UNPACK(face->v.offset) / 32768.0f;
        if (face->shot) {
            face->shot = (MeshRecord108 *)((u32)face->shot + base);
        }
    }
}
