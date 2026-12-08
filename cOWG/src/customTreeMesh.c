#include "customTreeMesh.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>



void StaticMeshAddBranch(
    StaticMeshBatch *batch,
    Vector3 start,
    Vector3 end,
    float radiusStart,
    float radiusEnd,
    int slices,
    Color color
)
{
    if (!batch || slices < 3)
        return;

    Vector3 direction = Vector3Subtract(end, start);

    float length = Vector3Length(direction);

    if (length <= 0.001f)
        return;

    direction = Vector3Normalize(direction);

    /*
     * Pick a reference vector that isn't parallel to
     * the branch direction.
     */
    Vector3 reference;

    if (fabsf(direction.y) < 0.9f)
        reference = (Vector3){0.0f, 1.0f, 0.0f};
    else
        reference = (Vector3){1.0f, 0.0f, 0.0f};

    /*
     * Build an orthonormal basis around the branch.
     */
    Vector3 right = Vector3Normalize(
        Vector3CrossProduct(reference, direction)
    );

    Vector3 up = Vector3Normalize(
        Vector3CrossProduct(direction, right)
    );

    float step = 2.0f * PI / (float)slices;

    /*
     * --------------------------------------------------------
     * SIDE
     * --------------------------------------------------------
     */

    for (int i = 0; i < slices; i++)
    {
        float a0 = i * step;
        float a1 = (i + 1) * step;

        float c0 = cosf(a0);
        float s0 = sinf(a0);

        float c1 = cosf(a1);
        float s1 = sinf(a1);

        Vector3 radial0 = Vector3Add(
            Vector3Scale(right, c0),
            Vector3Scale(up, s0)
        );

        Vector3 radial1 = Vector3Add(
            Vector3Scale(right, c1),
            Vector3Scale(up, s1)
        );

        Vector3 p0 = Vector3Add(
            start,
            Vector3Scale(radial0, radiusStart)
        );

        Vector3 p1 = Vector3Add(
            start,
            Vector3Scale(radial1, radiusStart)
        );

        Vector3 p2 = Vector3Add(
            end,
            Vector3Scale(radial1, radiusEnd)
        );

        Vector3 p3 = Vector3Add(
            end,
            Vector3Scale(radial0, radiusEnd)
        );

        Vector3 n0 = Vector3Normalize(radial0);
        Vector3 n1 = Vector3Normalize(radial1);

        /*
         * First triangle.
         *
         * Same winding convention used by the existing
         * cylinder implementation.
         */
        AddVertex(
            batch,
            p0,
            n0,
            (Vector2){0.0f, 0.0f},
            color
        );

        AddVertex(
            batch,
            p2,
            n1,
            (Vector2){1.0f, 1.0f},
            color
        );

        AddVertex(
            batch,
            p1,
            n1,
            (Vector2){1.0f, 0.0f},
            color
        );

        /*
         * Second triangle.
         */
        AddVertex(
            batch,
            p0,
            n0,
            (Vector2){0.0f, 0.0f},
            color
        );

        AddVertex(
            batch,
            p3,
            n0,
            (Vector2){0.0f, 1.0f},
            color
        );

        AddVertex(
            batch,
            p2,
            n1,
            (Vector2){1.0f, 1.0f},
            color
        );
    }

    /*
     * --------------------------------------------------------
     * START CAP
     * --------------------------------------------------------
     */

    Vector3 startNormal = Vector3Scale(direction, -1.0f);

    for (int i = 0; i < slices; i++)
    {
        float a0 = i * step;
        float a1 = (i + 1) * step;

        Vector3 radial0 = Vector3Add(
            Vector3Scale(right, cosf(a0)),
            Vector3Scale(up, sinf(a0))
        );

        Vector3 radial1 = Vector3Add(
            Vector3Scale(right, cosf(a1)),
            Vector3Scale(up, sinf(a1))
        );

        Vector3 p0 = Vector3Add(
            start,
            Vector3Scale(radial0, radiusStart)
        );

        Vector3 p1 = Vector3Add(
            start,
            Vector3Scale(radial1, radiusStart)
        );

        /*
         * Reverse winding so the cap faces outward.
         */
        AddTriangle(
            batch,
            start,
            p1,
            p0,
            startNormal,
            color
        );
    }

    /*
     * --------------------------------------------------------
     * END CAP
     * --------------------------------------------------------
     */

    for (int i = 0; i < slices; i++)
    {
        float a0 = i * step;
        float a1 = (i + 1) * step;

        Vector3 radial0 = Vector3Add(
            Vector3Scale(right, cosf(a0)),
            Vector3Scale(up, sinf(a0))
        );

        Vector3 radial1 = Vector3Add(
            Vector3Scale(right, cosf(a1)),
            Vector3Scale(up, sinf(a1))
        );

        Vector3 p0 = Vector3Add(
            end,
            Vector3Scale(radial0, radiusEnd)
        );

        Vector3 p1 = Vector3Add(
            end,
            Vector3Scale(radial1, radiusEnd)
        );

        AddTriangle(
            batch,
            end,
            p0,
            p1,
            direction,
            color
        );
    }
}
