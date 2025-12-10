#ifndef DBC_LINALG_H
#define DBC_LINALG_H

#include "dbc/math/math.h"

// Resources used during the design of this component:
// * https://github.com/datenwolf/linmath.h
// * The GLM source code
// * Real-Time Rendering, 4th Edition
// * https://www.kdab.com/projection-matrices-with-vulkan-part-1/

/*
Notes:

Most graphics libraries expect column major layouts, as such, matrices
are stored/accessed in the form of matrix[column][row]

Right now, this part of the library operates in a GLM-like coordinate space
*/

CPPGUARD

#define DBC_LINALG_PREAMBLE static inline

#define LINALG_DEFINE_FLOAT_VEC(n) \
typedef float vec##n[n]; \
DBC_LINALG_PREAMBLE void dbc_vec##n##Add(vec##n result, vec##n const a, vec##n const b) { \
    for(int i = 0; i < n; i++) { result[i] = a[i] + b[i]; } \
} \
DBC_LINALG_PREAMBLE void dbc_vec##n##Sub(vec##n result, vec##n const a, vec##n const b) { \
    for(int i = 0; i < n; i++) { result[i] = a[i] - b[i]; } \
} \
DBC_LINALG_PREAMBLE void dbc_vec##n##Scale(vec##n result, vec##n const a, float b) { \
    for(int i = 0; i < n; i++) { result[i] = a[i] * b; } \
} \
DBC_LINALG_PREAMBLE void dbc_vec##n##ScaleInPlace(vec##n a, float b) { \
    for(int i = 0; i < n; i++) { a[i] *= b; } \
} \
DBC_LINALG_PREAMBLE float dbc_vec##n##Dot(vec##n const a, vec##n const b) { \
    float sum = 0.0f; \
    for(int i = 0; i < n; i++) { sum += a[i] * b[i]; } \
    return sum; \
} \
DBC_LINALG_PREAMBLE float dbc_vec##n##Len(vec##n const a) { \
    return dbc_sqrtf(dbc_vec##n##Dot(a, a)); \
} \
DBC_LINALG_PREAMBLE void dbc_vec##n##Norm(vec##n result, vec##n const a) { \
    float k = 1.0f / dbc_vec##n##Len(a); \
    dbc_vec##n##Scale(result, a, k); \
} \
DBC_LINALG_PREAMBLE void dbc_vec##n##NormInPlace(vec##n a) { \
    float k = 1.0f / dbc_vec##n##Len(a); \
    dbc_vec##n##ScaleInPlace(a, k); \
} \
DBC_LINALG_PREAMBLE void dbc_vec##n##Dup(vec##n result, vec##n const a) { \
    for(int i = 0; i < n; i++) { result[i] = a[i]; } \
} \
DBC_LINALG_PREAMBLE void dbc_vec##n##Zero(vec##n result) { \
    for(int i = 0; i < n; i++) { result[i] = 0.0f; } \
} \
DBC_LINALG_PREAMBLE bool dbc_vec##n##Equal(const vec##n a, const vec##n b) { \
    for (int i = 0; i < n; i++) { if (a[i] != b[i]) { return false; } } return true; \
}

LINALG_DEFINE_FLOAT_VEC(2)
LINALG_DEFINE_FLOAT_VEC(3)
LINALG_DEFINE_FLOAT_VEC(4)

typedef vec3 mat3[3];
typedef vec4 mat4[4];

// Layout is w1, xi, yj, zk
typedef float quat[4];


/* mat4s behave a bit odd when passed via different methods. In some cases,
 * they can decay to a float pointer. But generally, functions that take a mat4
 * expect a float(*)[4]. So if you're having issues, this macro converts a float*
 * to the correct type to be accepted as a mat4 parameter
*/
#define DBC_FLOAT_TO_CONST_MAT4_ARG(ptr) ((const float(*)[4])(ptr))
#define DBC_FLOAT_TO_MAT4_ARG(ptr) ((float(*)[4])(ptr))

DBC_LINALG_PREAMBLE void dbc_vec3Cross(vec3 result, vec3 const a, vec3 const b) {
    result[0] = a[1]*b[2] - a[2]*b[1];
    result[1] = a[2]*b[0] - a[0]*b[2];
    result[2] = a[0]*b[1] - a[1]*b[0];
}

DBC_LINALG_PREAMBLE void dbc_vec3Outer(mat3 result, const vec3 a, const vec3 b) {
    for(int col = 0; col < 3; col++) {
        for(int row = 0; row < 3; row++) {
            result[col][row] = a[col] * b[row];
        }
    }
}

/** Promote a mat3 to a mat4 */
DBC_LINALG_PREAMBLE void dbc_mat3PromoteMat4(mat4 result, const mat3 mat) {
    for(int col = 0; col < 4; col++) {
        for(int row = 0; row < 4; row++) {
            result[col][row] = col < 3 && row < 3 ? mat[col][row] : 0.0f; 
        }
    }

    result[3][3] = 1.0f;
}

/** Create an identity matrix for a 3x3 matrix */
DBC_LINALG_PREAMBLE void dbc_mat3Identity(mat3 mat) {
    for(int col = 0; col < 3; col++) {
        for(int row = 0; row < 3; row++) {
            mat[col][row] = col == row ? 1.0f : 0.0f;
        }
    }
}

/** Duplicate a mat3 from one location to another */
DBC_LINALG_PREAMBLE void dbc_mat3Dup(mat3 result, const mat3 mat) {
    for(int col = 0; col < 3; col++) {
        dbc_vec3Dup(result[col], mat[col]);
    }
}

/** Create an identity matrix for a 4x4 matrix */
DBC_LINALG_PREAMBLE void dbc_mat4Identity(mat4 mat) {
    for(int col = 0; col < 4; col++) {
        for(int row = 0; row < 4; row++) {
            mat[col][row] = col == row ? 1.0f : 0.0f;
        }
    }
}

/** The main point of this macro is to allow writing
 * row-major matrix literals in source code, which are
 * easier to read */
#define dbc_mat4Literal( \
    x1, y1, z1, w1, \
    x2, y2, z2, w2, \
    x3, y3, z3, w3, \
    x4, y4, z4, w4  \
) { \
    { x1, x2, x3, x4 }, \
    { y1, y2, y3, y4 }, \
    { z1, z2, z3, z4 }, \
    { w1, w2, w3, w4 }, \
}

/** The main point of this macro is to allow writing
 * row-major matrix assignment in source code, which are
 * easier to read */
#define dbc_mat4Assign(m, \
    x1, y1, z1, w1, \
    x2, y2, z2, w2, \
    x3, y3, z3, w3, \
    x4, y4, z4, w4  \
) \
m[0][0] = x1; m[1][0] = x2; m[2][0] = x3; m[3][0] = x4; \
m[0][1] = y1; m[1][1] = y2; m[2][1] = y3; m[3][1] = y4; \
m[0][2] = z1; m[1][2] = z2; m[2][2] = z3; m[3][2] = z4; \
m[0][3] = w1; m[1][3] = w2; m[2][3] = w3; m[3][3] = w4;

DBC_LINALG_PREAMBLE void dbc_mat4Zero(mat4 mat) {
    memset(mat, 0, sizeof(mat4));
}

/** Duplicate a matrix from point to another. Equivalent to result = m */
DBC_LINALG_PREAMBLE void dbc_mat4Dup(mat4 result, const mat4 m) {
    for(int col = 0; col < 4; col++) {
        for(int row = 0; row < 4; row++) {
            result[col][row] = m[col][row];
        }
    }
}

DBC_LINALG_PREAMBLE void dbc_mat4Row(vec4 result, const mat4 m, int row) {
    for(int col = 0; col < 4; col++) {
        result[col] = m[col][row];
    }
}

DBC_LINALG_PREAMBLE void dbc_mat4Col(vec4 result, const mat4 m, int col) {
    for(int row = 0; row < 4; row++) {
        result[row] = m[col][row];
    }
}

DBC_LINALG_PREAMBLE void dbc_mat4Transpose(mat4 result, const mat4 m) {
    for(int col = 0; col < 4; col++) {
        for(int row = 0; row < 4; row++) {
            result[row][col] = m[col][row];
        }
    }
}

DBC_LINALG_PREAMBLE void dbc_mat4TransposeInPlace(mat4 m) {
    float temp;

    for(int col = 0; col < 4; col++) {
        for(int row = 0; row < 4; row++) {
            temp = m[col][row];
            m[col][row] = m[row][col];
            m[row][col] = temp;
        }
    }
}

DBC_LINALG_PREAMBLE void dbc_mat4Add(mat4 result, const mat4 a, const mat4 b) {
    for(int col = 0; col < 4; col++) {
        dbc_vec4Add(result[col], a[col], b[col]);
    }
}

DBC_LINALG_PREAMBLE void dbc_mat4Sub(mat4 result, const mat4 a, const mat4 b) {
    for(int col = 0; col < 4; col++) {
        dbc_vec4Sub(result[col], a[col], b[col]);
    }
}

DBC_LINALG_PREAMBLE void dbc_mat4Mul(mat4 result, const mat4 a, const mat4 b) {
    for(int col = 0; col < 4; col++) {
        for(int row = 0; row < 4; row++) {
            result[col][row] = 0.0f;

            for(int k = 0; k < 4; k++) {
                result[col][row] += a[k][row] * b[col][k];
            }
        }
    }
}

DBC_LINALG_PREAMBLE void dbc_mat4MulInPlace(mat4 a, const mat4 b) {
    mat4 temp;
    dbc_mat4Dup(temp, a);
    dbc_mat4Mul(a, temp, b);
}

DBC_LINALG_PREAMBLE void dbc_mat4MulVec4(vec4 result, const mat4 a, const vec4 b) {
    for(int row = 0; row < 4; row++) {
        result[row] = 0.0f;

        for(int col = 0; col < 4; col++) {
            result[row] += a[col][row] * b[col];
        }
    }
}

DBC_LINALG_PREAMBLE void dbc_mat4Scale(mat4 result, const mat4 a, const vec3 elements) {
    for(int col = 0; col < 4; col++) {
        for(int row = 0; row < 4; row++) {
            result[col][row] = col == row ? a[col][row] * elements[col] : a[col][row];
        }
    }
}

DBC_LINALG_PREAMBLE void dbc_mat4ScaleInPlace(mat4 a, const vec3 elements) {
    a[0][0] *= elements[0];
    a[1][1] *= elements[1];
    a[2][2] *= elements[2];
}

DBC_LINALG_PREAMBLE void dbc_mat4Translate(mat4 result, const mat4 a, const vec3 direction) {
    for(int col = 0; col < 4; col++) {
        for(int row = 0; row < 4; row++) {
            result[col][row] = col == 3 && row < 4 ? a[col][row] + direction[row] : a[col][row];
        }
    }
}

DBC_LINALG_PREAMBLE void dbc_mat4TranslateInPlace(mat4 a, const vec3 direction) {
    a[3][0] += direction[0];
    a[3][1] += direction[1];
    a[3][2] += direction[2];
}

DBC_LINALG_PREAMBLE void dbc_mat4SetPos(mat4 a, const vec3 pos) {
    a[3][0] = pos[0];
    a[3][1] = pos[1];
    a[3][2] = pos[2];
}

DBC_LINALG_PREAMBLE void dbc_mat4Perspective(mat4 result, float fovy, float aspect, float near, float far) {
    dbc_mat4Zero(result);
    float c = 1.0f / dbc_tanf(fovy / 2.0f);

    result[0][0] = c / aspect;
    result[1][1] = c;
    result[2][2] = -(far + near) / (far - near);
    result[2][3] = -1.0f;
    result[3][2] = -(2.0f * far * near) / (far - near);
}


DBC_LINALG_PREAMBLE void dbc_mat4Lookat(mat4 result, const vec3 pos, const vec3 target, const vec3 cameraUp) {
    vec3 front;
    vec3 side;
    vec3 up;

    dbc_vec3Sub(front, target, pos);
    dbc_vec3NormInPlace(front);

    dbc_vec3Cross(side, front, cameraUp);
    dbc_vec3NormInPlace(side);

    dbc_vec3Cross(up, side, front);


    dbc_mat4Identity(result);

    result[0][0] = side[0];
    result[1][0] = side[1];
    result[2][0] = side[2];

    result[0][1] = up[0];
    result[1][1] = up[1];
    result[2][1] = up[2];

    result[0][2] = -front[0];
    result[1][2] = -front[1];
    result[2][2] = -front[2];

    result[3][0] = -dbc_vec3Dot(side, pos);
    result[3][1] = -dbc_vec3Dot(up, pos);
    result[3][2] = dbc_vec3Dot(front, pos);

    result[3][3] = 1.0f;
}

/** Produce an arbitrary orthographic perspective matrix */
DBC_LINALG_PREAMBLE void dbc_mat4Ortho(mat4 result, float left, float right, float bottom, float top, float near, float far) {
    dbc_mat4Identity(result);
    result[0][0] = 2.0f / (right - left);
    result[1][1] = 2.0f / (top - bottom);
    result[2][2] = -2.0f / (far - near);
    result[3][0] = -(right + left) / (right - left);
    result[3][1] = -(top + bottom) / (top - bottom);
    result[3][2] = -(far + near) / (far - near);
}

/** A screen space matrix is a special case of an orthographic matrix that
 * essentially maps the input ranges precisely to GL's NDC, with the
 * origin at the top left of the window. It's useful for things like UI
 * elements. It can still be fully treated as an orthographic matrix.
 *
 * In Vulkan, you'll need to apply the depth correction.
 *
 * @param result The output
 * @param width The width of the window
 * @param height The height of the window
 * @param depth The total available depth of the window, mapped as [-d/2, d/2]
 */
DBC_LINALG_PREAMBLE void dbc_mat4Screenspace(mat4 result, float width, float height, float depth) {
    dbc_mat4Ortho(result, 0, width, 0, height, -depth / 2.0f, depth / 2.0f);
}

DBC_LINALG_PREAMBLE void dbc_mat4FromPosAngle(mat4 result, const vec3 pos, const vec3 angle) {
    #define cos dbc_cosf
    #define sin dbc_sinf

    mat4 translation = dbc_mat4Literal(
         1.0f, 0.0f, 0.0f, pos[0],
         0.0f, 1.0f, 0.0f, pos[1],
         0.0f, 0.0f, 1.0f, pos[2],
         0.0f, 0.0f, 0.0f, 1.0f
    );

    mat4 rotX = dbc_mat4Literal(
        1.0f, 0.0f,          0.0f,           0.0f,
        0.0f, cos(angle[0]), -sin(angle[0]), 0.0f,
        0.0f, sin(angle[0]), cos(angle[0]),  0.0f,
        0.0f, 0.0f,          0.0f,           1.0f
    );

    mat4 rotY = dbc_mat4Literal(
        cos(angle[1]),  0.0f, sin(angle[1]), 0.0f,
        0.0f,           1.0f, 0.0f,          0.0f,
        -sin(angle[1]), 0.0f, cos(angle[1]), 0.0f,
        0.0f,           0.0f, 0.0f,          1.0f
    );

    mat4 rotZ = dbc_mat4Literal(
        cos(angle[2]), -sin(angle[2]), 0.0f, 0.0f,
        sin(angle[2]), cos (angle[2]), 0.0f, 0.0f,
        0.0f,          0.0f,           1.0f, 0.0f,
        0.0f,          0.0f,           0.0f, 1.0f
    );

    dbc_mat4Dup(result, translation);
    dbc_mat4MulInPlace(result, rotZ);
    dbc_mat4MulInPlace(result, rotY);
    dbc_mat4MulInPlace(result, rotX);

    #undef cos
    #undef sin
}

DBC_LINALG_PREAMBLE void dbc_mat4VulkanDepthCorrection(mat4 projection) {

    mat4 correction = dbc_mat4Literal(
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.5f, 0.5f,
        0.0f, 0.0f, 0.0f, 1.0f
    );

    mat4 temp;
    dbc_mat4Mul(temp, correction, projection);
    dbc_mat4Dup(projection, temp);
}




DBC_LINALG_PREAMBLE void dbc_quatIdentity(quat q) {
    q[0] = 1.0f;
    q[1] = 0.0f;
    q[2] = 0.0f;
    q[3] = 0.0f;
}

DBC_LINALG_PREAMBLE void dbc_quatDup(quat result, const quat q) {
    memcpy(result, q, sizeof(float) * 4);
}

DBC_LINALG_PREAMBLE void dbc_quatConjugate(quat result, const quat q) {
    result[0] = q[0];
    result[1] = -q[1];
    result[2] = -q[2];
    result[3] = -q[3];
}

DBC_LINALG_PREAMBLE void dbc_quatNormalize(quat result, const quat q) {
    float scale = 1.0f / dbc_sqrtf(
        q[0] * q[0] +
        q[1] * q[1] +
        q[2] * q[2] +
        q[3] * q[3]
    );

    result[0] = q[0] * scale;
    result[1] = q[1] * scale;
    result[2] = q[2] * scale;
    result[3] = q[3] * scale;
}

DBC_LINALG_PREAMBLE void dbc_quatNormalizeInPlace(quat q) {
    float scale = 1.0f / dbc_sqrtf(
        q[0] * q[0] +
        q[1] * q[1] +
        q[2] * q[2] +
        q[3] * q[3]
    );

    q[0] *= scale;
    q[1] *= scale;
    q[2] *= scale;
    q[3] *= scale;
}

DBC_LINALG_PREAMBLE void dbc_quatMult(quat result, const quat q1, const quat q2) {
    result[0] = q1[0] * q2[0] - q1[1] * q2[1] - q1[2] * q2[2] - q1[3] * q2[3];
    result[1] = q1[0] * q2[1] + q1[1] * q2[0] + q1[2] * q2[3] - q1[3] * q2[2];
    result[2] = q1[0] * q2[2] - q1[1] * q2[3] + q1[2] * q2[0] + q1[3] * q2[1];
    result[3] = q1[0] * q2[3] + q1[1] * q2[2] - q1[2] * q2[1] + q1[3] * q2[0];
}

DBC_LINALG_PREAMBLE void dbc_quatRotationAxis(quat result, const vec3 axis, float radians) {
    float halfAngle = radians / 2.0f;
    float s = dbc_signf(halfAngle);

    vec3 axisNorm;
    dbc_vec3Norm(axisNorm, axis);

    result[0] = dbc_cosf(halfAngle);
    result[1] = axisNorm[0] * s;
    result[2] = axisNorm[1] * s;
    result[3] = axisNorm[2] * s;
}

DBC_LINALG_PREAMBLE void dbc_quatRotateVector(vec3 result, const quat q, const vec3 vec) {
    quat p = { 0.0f, vec[0], vec[1], vec[2] };

    quat qp;
    dbc_quatMult(qp, q, p);

    quat qConj;
    dbc_quatConjugate(qConj, q);

    quat qpqConj;
    dbc_quatMult(qpqConj, qp, qConj);

    result[0] = qpqConj[0];
    result[1] = qpqConj[1];
    result[2] = qpqConj[2];
}

DBC_LINALG_PREAMBLE void dbc_quatSlerp(quat result, const quat q1, const quat q2, float t) {
    float cosHalfTheta = q1[0] * q2[0] + q1[1] * q2[1] + q1[2] * q2[2] + q1[3] * q2[3];

    // If q1=q2 or q1=-q2 then theta = 0 and we can return q1
    if (dbc_absf(cosHalfTheta) >= 0.999f) {
       result[0] = q1[0];
       result[1] = q1[1];
       result[2] = q1[2];
       result[3] = q1[3];
       return;
    }

    float halfTheta = dbc_acosf(cosHalfTheta);
    float sinHalfTheta = dbc_sqrtf(1.0f - cosHalfTheta * cosHalfTheta);

    // If theta = 180 degrees then result is not fully defined
    // we could rotate around any axis normal to q1 or q2
    if (dbc_absf(sinHalfTheta) < 0.001f) {
        result[0] = q1[0] * 0.5f + q2[0] * 0.5f;
        result[1] = q1[1] * 0.5f + q2[1] * 0.5f;
        result[2] = q1[2] * 0.5f + q2[2] * 0.5f;
        result[3] = q1[3] * 0.5f + q2[3] * 0.5f;
        return;
    }

    float ratioA = dbc_sinf((1.0f - t) * halfTheta) / sinHalfTheta;
    float ratioB = dbc_sinf(t * halfTheta) / sinHalfTheta;

    result[0] = q1[0] * ratioA + q2[0] * ratioB;
    result[1] = q1[1] * ratioA + q2[1] * ratioB;
    result[2] = q1[2] * ratioA + q2[2] * ratioB;
    result[3] = q1[3] * ratioA + q2[3] * ratioB;
}

DBC_LINALG_PREAMBLE void dbc_quatFromEuler(quat result, const vec3 angles) {
    float p = angles[0] * 0.5f;
    float y = angles[1] * 0.5f;
    float r = angles[2] * 0.5f;

    // Precompute sine and cosine values
    float sinp = dbc_sinf(p);
    float siny = dbc_sinf(y);
    float sinr = dbc_sinf(r);
    float cosp = dbc_cosf(p);
    float cosy = dbc_cosf(y);
    float cosr = dbc_cosf(r);

    result[0] = cosp * cosy * cosr - sinp * siny * sinr;  // w
    result[1] = sinp * cosy * cosr + cosp * siny * sinr;  // x
    result[2] = cosp * siny * cosr - sinp * cosy * sinr;  // y
    result[3] = cosp * cosy * sinr + sinp * siny * cosr;  // z
}

DBC_LINALG_PREAMBLE void dbc_quatToMat4(mat4 result, const quat q) {
    float xx = q[1] * q[1];
    float yy = q[2] * q[2];
    float zz = q[3] * q[3];
    float xy = q[1] * q[2];
    float xz = q[1] * q[3];
    float yz = q[2] * q[3];
    float wx = q[0] * q[1];
    float wy = q[0] * q[2];
    float wz = q[0] * q[3];

    dbc_mat4Assign(result,
        1.0f - 2.0f * (yy + zz),    2.0f * (xy + wz),           2.0f * (xz - wy),           0.0f,
        2.0f * (xy + wz),           1.0f - 2.0f * (xx + zz),    2.0f * (yz + wx),           0.0f,
        2.0f * (xz - wy),           2.0f * (yz + wx),           1.0f - 2.0f * (xx + yy),    0.0f,
        0.0f,                       0.0f,                       0.0f,                       1.0f
    );
}

DBC_LINALG_PREAMBLE void dbc_mat4AngleToQuat(quat result, const mat4 m) {
    float trace = m[0][0] + m[1][1] + m[2][2];

    if (trace > 0.0f) {
        float s = 0.5f / dbc_sqrtf(trace + 1.0f);

        result[0] = 02.5f / s;               // w
        result[1] = (m[2][1] - m[1][2]) * s; // x
        result[2] = (m[0][2] - m[2][0]) * s; // y
        result[3] = (m[1][0] - m[0][1]) * s; // z
    }
    else {

        if (m[0][0] > m[1][1] && m[0][0] > m[2][2]) {
            float s = 2.0f * dbc_sqrtf(1.0f + m[0][0] - m[1][1] - m[2][2]);

            result[0] = (m[2][1] - m[1][2]) / s;    // w
            result[1] = 0.25f * s;                  // x
            result[2] = (m[0][1] + m[1][0]) / s;    // y
            result[3] = (m[0][2] + m[2][0]) / s;    // z
        } else if (m[1][1] > m[2][2]) {
            float s = 2.0f * dbc_sqrtf(1.0f + m[1][1] - m[0][0] - m[2][2]);

            result[0] = (m[0][2] - m[2][0]) / s;    // w
            result[1] = (m[0][1] + m[1][0]) / s;    // x
            result[2] = 0.25f * s;                  // y
            result[3] = (m[1][2] + m[2][1]) / s;    // z
        } else {
            float s = 2.0f * dbc_sqrtf(1.0f + m[2][2] - m[0][0] - m[1][1]);

            result[0] = (m[1][0] - m[0][1]) / s;    // w
            result[1] = (m[0][2] + m[2][0]) / s;    // x
            result[2] = (m[1][2] + m[2][1]) / s;    // y
            result[3] = 0.25f * s;                  // z
        }
    }

    dbc_quatNormalizeInPlace(result);
}



DBC_LINALG_PREAMBLE void dbc_mat4Decompose(const mat4 m, vec3 pos, vec3 scale, quat angle) {
    pos[0] = m[3][0];
    pos[1] = m[3][1];
    pos[2] = m[3][2];

    scale[0] = dbc_sqrtf(m[0][0]*m[0][0] + m[0][1]*m[0][1] + m[0][2]*m[0][2]);
    scale[1] = dbc_sqrtf(m[1][0]*m[1][0] + m[1][1]*m[1][1] + m[1][2]*m[1][2]);
    scale[2] = dbc_sqrtf(m[2][0]*m[2][0] + m[2][1]*m[2][1] + m[2][2]*m[2][2]);

    mat4 rotMat;
    rotMat[0][0] = m[0][0] / scale[0];
    rotMat[0][1] = m[0][1] / scale[0];
    rotMat[0][2] = m[0][2] / scale[0];
    rotMat[0][3] = 0.0f;

    rotMat[1][0] = m[1][0] / scale[1];
    rotMat[1][1] = m[1][1] / scale[1];
    rotMat[1][2] = m[1][2] / scale[1];
    rotMat[1][3] = 0.0f;

    rotMat[2][0] = m[2][0] / scale[2];
    rotMat[2][1] = m[2][1] / scale[2];
    rotMat[2][2] = m[2][2] / scale[2];
    rotMat[2][3] = 0.0f;

    rotMat[3][0] = 0.0f;
    rotMat[3][1] = 0.0f;
    rotMat[3][2] = 0.0f;
    rotMat[3][3] = 1.0f;

    dbc_mat4AngleToQuat(angle, rotMat);
}

DBC_LINALG_PREAMBLE void dbc_mat4Compose(mat4 result, const vec3 pos, const vec3 scale, const quat angle) {
    mat4 m;
    dbc_mat4Identity(m);
    dbc_mat4TranslateInPlace(m, pos);
    dbc_mat4ScaleInPlace(m, scale);

    mat4 rot;
    dbc_quatToMat4(rot, angle);

    dbc_mat4MulInPlace(m, rot);

    dbc_mat4Dup(result, m);
}


CPPEND

#endif //DBC_LINALG_H