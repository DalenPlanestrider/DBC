#include "dbc/math/linalg.h"
#include "dbc/system/time.h"
#include "dbc/core/log.h"

#include <concepts>
#include <type_traits>

#define GLM_FORCE_RADIANS
#define GLM_ENABLE_EXPERIMENTAL

#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtx/transform.hpp"
#include "glm/gtc/type_ptr.hpp"

static const float epsilon = 0.001f;

template<typename T>
concept TwoByOne = std::same_as<T, float*> || std::same_as<T, glm::vec2>;

template<typename T>
concept ThreeByOne = std::same_as<T, float*> || std::same_as<T, glm::vec3>;

template<typename T>
concept FourByOne = std::same_as<T, float*> || std::same_as<T, glm::vec4>;

template<typename T>
concept ThreeByThree = std::same_as<T, float(*)[3]> || std::same_as<T, glm::mat3>;

template<typename T>
concept FourByFour = std::same_as<T, float(*)[4]> || std::same_as<T, glm::mat4>;

bool floatEqual(float a, float b) { return dbc_cmpfEpsilon(a, b, epsilon); }
bool layoutEqual(float* a, float* b, size_t count) {
    for(size_t i = 0; i < count; i++) {
        if (!dbc_cmpfEpsilon(a[i], b[i], epsilon)) { return false; }
    }

    return true;
}

template<typename T, typename U>
    requires TwoByOne<T> && TwoByOne<U>
bool equal(T a, U b) {
    for(size_t i = 0; i < 2; i++) {
        if (!floatEqual(a[i], b[i])) { return false; }
    }

    return true;
}

template<typename T, typename U>
    requires ThreeByOne<T> && ThreeByOne<U>
bool equal(T a, U b) {
    for(size_t i = 0; i < 3; i++) {
        if (!floatEqual(a[i], b[i])) { return false; }
    }

    return true;
}

template<typename T, typename U>
    requires FourByOne<T> && FourByOne<U>
bool equal(T a, U b) {
    for(size_t i = 0; i < 4; i++) {
        if (!floatEqual(a[i], b[i])) { return false; }
    }

    return true;
}

template<typename T, typename U>
    requires ThreeByThree<T> && ThreeByThree<U>
bool equal(T a, U b) {
    for(size_t i = 0; i < 3; i++) {
        for(size_t j = 0; j < 3; j++) {
            if (!floatEqual(a[i][j], b[i][j])) { return false; }
        }
    }

    return true;
}

template<typename T, typename U>
    requires FourByFour<T> && FourByFour<U>
bool equal(T a, U b) {
    for(size_t i = 0; i < 4; i++) {
        for(size_t j = 0; j < 4; j++) {
            if (!floatEqual(a[i][j], b[i][j])) { return false; }
        }
    }

    return true;
}

bool equal(float a, float b) { return floatEqual(a, b); }

const char* testName = NULL;

#define TEST(name) bool name() { testName = #name;
#define ASSERT(cond, msg, ...) if (!(cond)) { DBC_ERROR(msg __VA_OPT__(,) __VA_ARGS__); return false; }

#if 1
TEST(vec2Add)
    vec2 v1 = { 1.0f, 2.0f };
    vec2 v2 = { 3.0f, 4.0f };

    vec2 sum;
    dbc_vec2Add(sum, v1, v2);

    ASSERT(equal(sum, glm::vec2(4.0f, 6.0f)), "vec2 addition: Expected (4, 6), got ({float}, {float})", sum[0], sum[1]);
    return true;
}

TEST(vec2Sub)
    vec2 v1 = { 1.0f, 2.0f };
    vec2 v2 = { 3.0f, 4.0f };

    vec2 val;
    dbc_vec2Sub(val, v2, v1);

    ASSERT(equal(val, glm::vec2(2.0f, 2.0f)), "vec2 subtraction: Expected (2, 2), got ({float}, {float})", val[0], val[1]);
    return true;
}

TEST(vec2Scale)
    vec2 v1 = { 2.5f, 3.5f };
    float scale = 0.5;

    vec2 scaled;
    dbc_vec2Scale(scaled, v1, scale);

    ASSERT(equal(scaled, glm::vec2(1.25f, 1.75f)), "vec2 scale: Expected (1.25, 1.75), got ({float}, {float})", scaled[0], scaled[1]);
    return true;
}

TEST(vec2ScaleInPlace)
    vec2 v1 = { 2.5f, 3.5f };
    float scale = 0.5;

    dbc_vec2ScaleInPlace(v1, scale);

    ASSERT(equal(v1, glm::vec2(1.25f, 1.75f)), "vec2 scale: Expected (1.25, 1.75), got ({float}, {float})", v1[0], v1[1]);
    return true;
}

TEST(vec2Dot)
    vec2 v1 = { 3.0f, 2.0f };
    vec2 v2 = { 4.0f, 9.0f };
    float expect = 30.0f;

    float dot = dbc_vec2Dot(v1, v2);

    ASSERT(equal(dot, expect), "vec2 dot: Expected 30, got {float}", dot);
    return true;
}

TEST(vec2Len)
    vec2 v1 = { 2.4f, 3.1f };
    float expect = 3.9204590f;
    float len = dbc_vec2Len(v1);

    ASSERT(equal(expect, len), "vec2 len: Expect ~3.92, got {float}", len);
    return true;
}

TEST(vec2Norm)
    vec2 v1 = { 3.0f, 4.0f };
    auto expect = glm::vec2(0.6f, 0.8f);

    vec2 n;
    dbc_vec2Norm(n, v1);

    ASSERT(equal(n, expect), "vec2 norm: Expect (0.6, 0.8), got ({float}, {float})", n[0], n[1]);
    return true;
}

TEST(vec2NormInPlace)
    vec2 v1 = { 3.0f, 4.0f };
    auto expect = glm::vec2(0.6f, 0.8f);

    dbc_vec2NormInPlace(v1);

    ASSERT(equal(v1, expect), "vec2 norm: Expect (0.6, 0.8), got ({float}, {float})", v1[0], v1[1]);
    return true;
}

TEST(vec2Dup)
    vec2 v1 = { 7.0f, 8.0f };
    vec2 v2 = {0};
    glm::vec2 expect(7.0f, 8.0f);

    dbc_vec2Dup(v2, v1);

    ASSERT(equal(v2, expect), "vec2 dup: Expect (7, 8), got ({float}, {float})", v2[0], v2[1]);
    return true;
}








TEST(vec3Add)
    vec3 v1 = { 1.0f, 2.0f, 3.0f };
    vec3 v2 = { 4.0f, 5.0f, 6.0f };

    vec3 sum;
    dbc_vec3Add(sum, v1, v2);

    ASSERT(equal(sum, glm::vec3(5.0f, 7.0f, 9.0f)), "vec3 addition: Expected (5, 7, 9), got ({float}, {float}, {float})", sum[0], sum[1], sum[2]);
    return true;
}


TEST(vec3Sub)
    vec3 v1 = { 1.0f, 2.0f, 3.0f };
    vec3 v2 = { 4.0f, 5.0f, 6.0f };

    vec3 val;
    dbc_vec3Sub(val, v2, v1);

    ASSERT(equal(val, glm::vec3(3.0f, 3.0f, 3.0f)), "vec3 subtraction: Expected (3, 3, 3), got ({float}, {float}, {float})", val[0], val[1], val[2]);
    return true;
}

TEST(vec3Scale)
    vec3 v1 = { 1.0f, 2.0f, 3.0f };
    float scale = 0.5;

    vec3 scaled;
    dbc_vec3Scale(scaled, v1, scale);

    ASSERT(equal(scaled, glm::vec3(0.5f, 1.0f, 1.5f)), "vec3 scale: Expected (0.5, 1.0, 1.f), got ({float}, {float}, {float})", scaled[0], scaled[1], scaled[2]);
    return true;
}

TEST(vec3ScaleInPlace)
    vec3 v1 = { 1.0f, 2.0f, 3.0f };
    float scale = 0.5;

    dbc_vec3ScaleInPlace(v1, scale);

    ASSERT(equal(v1, glm::vec3(0.5f, 1.0f, 1.5f)), "vec3 scale: Expected (0.5, 1.0, 1.f), got ({float}, {float}, {float})", v1[0], v1[1], v1[2]);
    return true;
}

TEST(vec3Dot)
    vec3 v1 = { 1.0f, 2.0f, 3.0f };
    vec3 v2 = { 4.0f, 5.0f, 6.0 };
    float expect = 32.0f;

    float dot = dbc_vec3Dot(v1, v2);

    ASSERT(equal(dot, expect), "vec3 dot: Expected 32, got {float}", dot);
    return true;
}

TEST(vec3Len)
    vec3 v1 = { 7.0f, 8.0, 9.0 };
    float expect = 13.9283882f;
    float len = dbc_vec3Len(v1);

    ASSERT(equal(expect, len), "vec3 len: Expect ~13.928, got {float}", len);
    return true;
}

TEST(vec3Norm)
    vec3 v1 = { 3.0f, 4.0f, 5.0f };
    auto expect = glm::vec3(0.4242640687119285f, 0.565685424949238f, 0.7071067811865475);

    vec3 n;
    dbc_vec3Norm(n, v1);

    ASSERT(equal(n, expect), "vec3 norm: Expect ~(0.424, 0.566, 0.707), got ({float}, {float}, {float})", n[0], n[1], n[2]);
    return true;
}

TEST(vec3NormInPlace)
    vec3 v1 = { 7.0f, 8.0f, 9.0f };
    auto expect = glm::vec3(0.5025707110324167f, 0.5743665268941905f, 0.6461623427559643f);

    dbc_vec3NormInPlace(v1);

    ASSERT(equal(v1, expect), "vec3 norm: Expect ~(0.5, 0.57, 0.64), got ({float}, {float}, {float})", v1[0], v1[1], v1[2]);
    return true;
}

TEST(vec3Dup)
    vec3 v1 = { 7.0f, 8.0f, 9.0f };
    vec3 v2 = {0};
    glm::vec3 expect(7.0f, 8.0f, 9.0f);

    dbc_vec3Dup(v2, v1);

    ASSERT(equal(v2, expect), "vec3 dup: Expect (7, 8, 9), got ({float}, {float}, {float})", v2[0], v2[1], v2[2]);
    return true;
}

TEST(vec3Cross)
    vec3 v1 = { 1.0f, 2.0f, 3.0f };
    vec3 v2 = { 3.0f, 4.0f, 5.0f };
    vec3 result;
    glm::vec3 expect(-2.0f, 4.0f, -2.0f);

    dbc_vec3Cross(result, v1, v2);

    ASSERT(equal(result, expect), "vec3 cross: Expect (-2, 4, -2), got ({float}, {float}, {float})", result[0], result[1], result[2]);
    return true;
}

TEST(vec3Outer)
    vec3 v1 = { 1.0f, 2.0f, 3.0f };
    vec3 v2 = { 4.0f, 5.0f, 6.0f };
    mat3 result;

    dbc_vec3Outer(result, v1, v2);

    // The result should be:
    // [1 * 4  1 * 5  1 * 6]   [4  5  6]
    // [2 * 4  2 * 5  2 * 6] = [8  10 12]
    // [3 * 4  3 * 5  3 * 6]   [12 15 18]

    glm::mat3 expected(
        4.0f,  5.0f,  6.0f,
        8.0f, 10.0f, 12.0f,
        12.0f, 15.0f, 18.0f
    );

    ASSERT(equal(result, expected), "vec3 outer product failed");
    return true;
}


TEST(vec4Add)
    vec4 v1 = { 1.0f, 2.0f, 3.0f, 4.0f };
    vec4 v2 = { 4.0f, 5.0f, 6.0f, 7.0f };

    vec4 sum;
    dbc_vec4Add(sum, v1, v2);

    ASSERT(equal(sum, glm::vec4(5.0f, 7.0f, 9.0f, 11.0f)), "vec4 addition: Expected (5, 7, 9, 11), got ({float}, {float}, {float}, {float})", sum[0], sum[1], sum[2], sum[3]);
    return true;
}

TEST(vec4Sub)
    vec4 v1 = { 1.0f, 2.0f, 3.0f, 4.0f };
    vec4 v2 = { 4.0f, 5.0f, 6.0f, 7.0f };

    vec4 val;
    dbc_vec4Sub(val, v2, v1);

    ASSERT(equal(val, glm::vec4(3.0f, 3.0f, 3.0f, 3.0f)), "vec4 subtraction: Expected (3, 3, 3, 3), got ({float}, {float}, {float}, {float})", val[0], val[1], val[2], val[3]);
    return true;
}

TEST(vec4Scale)
    vec4 v1 = { 1.0f, 2.0f, 3.0f, 4.0f };
    float scale = 0.5;

    vec4 scaled;
    dbc_vec4Scale(scaled, v1, scale);

    ASSERT(equal(scaled, glm::vec4(0.5f, 1.0f, 1.5f, 2.0f)), "vec4 scale: Expected (0.5, 1.0, 1.5, 2.0), got ({float}, {float}, {float}, {float})", scaled[0], scaled[1], scaled[2], scaled[3]);
    return true;
}

TEST(vec4ScaleInPlace)
    vec4 v1 = { 1.0f, 2.0f, 3.0f, 4.0f };
    float scale = 0.5;

    dbc_vec4ScaleInPlace(v1, scale);

    ASSERT(equal(v1, glm::vec4(0.5f, 1.0f, 1.5f, 2.0f)), "vec4 scale: Expected (0.5, 1.0, 1.5, 2.0), got ({float}, {float}, {float}, {float})", v1[0], v1[1], v1[2], v1[3]);
    return true;
}

TEST(vec4Dot)
    vec4 v1 = { 1.0f, 2.0f, 3.0f, 4.0f };
    vec4 v2 = { 4.0f, 5.0f, 6.0f, 7.0f };
    float expect = 60.0f;  // 1*4 + 2*5 + 3*6 + 4*7

    float dot = dbc_vec4Dot(v1, v2);

    ASSERT(equal(dot, expect), "vec4 dot: Expected 60, got {float}", dot);
    return true;
}

TEST(vec4Len)
    vec4 v1 = { 7.0f, 8.0f, 9.0f, 10.0f };
    float expect = 17.146428f;  // sqrt(7^2 + 8^2 + 9^2 + 10^2)
    float len = dbc_vec4Len(v1);

    ASSERT(equal(expect, len), "vec4 len: Expect ~17.146, got {float}", len);
    return true;
}

TEST(vec4Norm)
    vec4 v1 = { 7.0f, 8.0f, 9.0f, 10.0f };
    auto expect = glm::vec4(0.408253f, 0.466576f, 0.524897f, 0.583219f);

    vec4 n;
    dbc_vec4Norm(n, v1);

    ASSERT(equal(n, expect), "vec4 norm: Expect ~(0.408, 0.467, 0.525, 0.583), got ({float}, {float}, {float}, {float})", n[0], n[1], n[2], n[3]);
    return true;
}

TEST(vec4NormInPlace)
    vec4 v1 = { 7.0f, 8.0f, 9.0f, 10.0f };
    auto expect = glm::vec4(0.408253f, 0.466576f, 0.524897f, 0.583219f);

    dbc_vec4NormInPlace(v1);

    ASSERT(equal(v1, expect), "vec4 norm: Expect ~(0.408, 0.467, 0.525, 0.583), got ({float}, {float}, {float}, {float})", v1[0], v1[1], v1[2], v1[3]);
    return true;
}

TEST(vec4Dup)
    vec4 v1 = { 7.0f, 8.0f, 9.0f, 10.0f };
    vec4 v2 = {0};
    glm::vec4 expect(7.0f, 8.0f, 9.0f, 10.0f);

    dbc_vec4Dup(v2, v1);

    ASSERT(equal(v2, expect), "vec4 dup: Expect (7, 8, 9, 10), got ({float}, {float}, {float}, {float})", v2[0], v2[1], v2[2], v2[3]);
    return true;
}

TEST(mat3Identity)
    mat3 m1;
    glm::mat3 expect(1.0f);
    dbc_mat3Identity(m1);

    ASSERT(equal(m1, expect), "mat3 identity");
    return true;
}

TEST(mat4Identity)
    mat4 m1;
    glm::mat4 expect(1.0f);
    dbc_mat4Identity(m1);

    ASSERT(equal(m1, expect), "mat4 identity");
    return true;
}

TEST(mat4Transpose)
    mat4 m1 = {
        { 1,  2,  3,  4  },
        { 5,  6,  7,  8  },
        { 9,  10, 11, 12 },
        { 13, 14, 15, 16 },
    };

    glm::mat4 m2(
        1, 2, 3, 4,
        5, 6, 7, 8,
        9, 10, 11, 12,
        13, 14, 15, 16
    );

    mat4 m1t;
    dbc_mat4Transpose(m1t, m1);
    glm::mat4 m2t = glm::transpose(m2);

    ASSERT(equal(m1t, m2t), "mat4 transpose");
    return true;
}

TEST(mat4Perspective)
    float fovy = dbc_degToRad(45.0f);
    float aspect = 800.0f / 600.0f;
    float near = 0.0f;
    float far = 100.0f;

    mat4 p1;
    dbc_mat4Perspective(p1, fovy, aspect, near, far);
    glm::mat4 p2 = glm::perspective(fovy, aspect, near, far);

    ASSERT(equal(p1, p2), "mat4 perspective");
    return true;
}

/* More accurately, these orthographic matrices are screen space matrices,
 * as is defined in dbc_mat4Screenspace, but that's fine. It lets us
 * do some input/output checking, which isn't super important on GL
 * ortho matrices, but is very helpful to ensure the vulkan correction
 * is working correctly.
 */

TEST(mat4Ortho)
    float width = 800.0f, height = 600.0f, near = -100.0f, far = 100.0f;

    mat4 p1;
    dbc_mat4Ortho(p1, 0, width, 0, height, near, far);
    glm::mat4 p2 = glm::ortho(0.0f, width, 0.0f, height, near, far);

    ASSERT(equal(p1, p2), "mat4 ortho");
    ASSERT(layoutEqual((float*)p1, glm::value_ptr(p2), 16), "mat4 ortho memory layouts don't match");

    vec4 pos = { 0.0f, 0.0f, near, 1.0f };
    float step = 0.01f;

    for(; pos[2] < far; pos[2] += step) {
        vec4 transformed;
        dbc_mat4MulVec4(transformed, p1, pos);

        ASSERT(INRANGE(transformed[2], -1.0f, 1.0f), "Z value transformed outside of GL NDC: {float} -> {float}", pos[2], transformed[2]);
    }

    pos[2] = near;

    vec4 transformed;
    dbc_mat4MulVec4(transformed, p1, pos);
    DBC_ASSERT(equal(transformed[2], 1.0f), "Z value at near not equal to 1.0");

    pos[2] = far;

    dbc_mat4MulVec4(transformed, p1, pos);
    DBC_ASSERT(equal(transformed[2], -1.0f), "Z value at far not equal to -1.0");


    return true;
}

TEST(mat4Vec4Mul)
    mat4 m1 = {
        { 1,  2,  3,  4  },
        { 5,  6,  7,  8  },
        { 9,  10, 11, 12 },
        { 13, 14, 15, 16 },
    };

    glm::mat4 m2(
        1, 2, 3, 4,
        5, 6, 7, 8,
        9, 10, 11, 12,
        13, 14, 15, 16
    );

    vec4 v1 = { 1.0f, 2.0f, 3.0f, 4.0f };
    glm::vec4 v2(1.0f, 2.0f, 3.0f, 4.0f);

    vec4 r1;
    dbc_mat4MulVec4(r1, m1, v1);
    glm::vec4 r2 = m2 * v2;

    ASSERT(equal(r1, r2), "mat4 * vec4");
    return true;
}

TEST(VKOrthoDepth)
    float width = 800.0f, height = 600.0f, near = -100.0f, far = 100.0f;

    mat4 ortho;
    dbc_mat4Ortho(ortho, 0, width, 0, height, near, far);

    dbc_mat4VulkanDepthCorrection(ortho);

    vec4 pos = { 0.0f, 0.0f, near, 1.0f };
    float step = 0.01f;

    for(; pos[2] < far; pos[2] += step) {
        vec4 transformed;
        dbc_mat4MulVec4(transformed, ortho, pos);

        ASSERT(INRANGE(transformed[2], 0.0f, 1.0f), "Z value transformed outside of Vulkan NDC: {float} -> {float}", pos[2], transformed[2]);
    }

    pos[2] = near;

    vec4 transformed;
    dbc_mat4MulVec4(transformed, ortho, pos);
    DBC_ASSERT(equal(transformed[2], 1.0), "Z value at near not equal to 1.0");

    pos[2] = far;

    dbc_mat4MulVec4(transformed, ortho, pos);
    DBC_ASSERT(equal(transformed[2], 0.0f), "Z value at far not equal to 0.0");

    return true;
}

typedef bool (*Test)();

Test tests[] = {
    vec2Add,
    vec2Sub,
    vec2Scale,
    vec2ScaleInPlace,
    vec2Dot,
    vec2Len,
    vec2Norm,
    vec2NormInPlace,
    vec3Add,
    vec3Sub,
    vec3Scale,
    vec3ScaleInPlace,
    vec3Dot,
    vec3Len,
    vec3Norm,
    vec3NormInPlace,
    vec3Cross,
    vec3Outer,
    vec4Add,
    vec4Sub,
    vec4Scale,
    vec4ScaleInPlace,
    vec4Dot,
    vec4Len,
    vec4Norm,
    vec4NormInPlace,
    mat3Identity,
    mat4Identity,
    mat4Transpose,
    mat4Perspective,
    mat4Ortho,
    mat4Vec4Mul,
    VKOrthoDepth,
};

int main(int argc, char** argv) {
    dbc_init(argc, argv);

    for(const auto& test : tests) {
        if (test()) {
            DBC_INFO("✅ {char*}", testName);
        }
        else {
            DBC_ERROR("❌ {char*}", testName);
        }
    }

    dbc_deinit();
    return 0;
}


#else








//#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#define GLM_FORCE_RADIANS
#define GLM_ENABLE_EXPERIMENTAL

#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtx/transform.hpp"


DBCMersenne mt;

#define test_epsilon 0.001f

#define randv3() { dbc_mersennef32(&mt), dbc_mersennef32(&mt), dbc_mersennef32(&mt) }
#define glmvec3(vec) glm::vec3(vec[0], vec[1], vec[2])
#define vec3equal(v1, v2) (dbc_cmpf(v1[0], v2[0]) && dbc_cmpf(v1[1], v2[1]) && dbc_cmpf(v1[2], v2[2]))
#define randmat4() { \
    { dbc_mersennef32(&mt), dbc_mersennef32(&mt), dbc_mersennef32(&mt), dbc_mersennef32(&mt) }, \
    { dbc_mersennef32(&mt), dbc_mersennef32(&mt), dbc_mersennef32(&mt), dbc_mersennef32(&mt) }, \
    { dbc_mersennef32(&mt), dbc_mersennef32(&mt), dbc_mersennef32(&mt), dbc_mersennef32(&mt) }, \
    { dbc_mersennef32(&mt), dbc_mersennef32(&mt), dbc_mersennef32(&mt), dbc_mersennef32(&mt) }, \
}
#define glmmat4(mat) glm::mat4( \
    mat[0][0], mat[0][1], mat[0][2], mat[0][3], \
    mat[1][0], mat[1][1], mat[1][2], mat[1][3], \
    mat[2][0], mat[2][1], mat[2][2], mat[2][3], \
    mat[3][0], mat[3][1], mat[3][2], mat[3][3] \
)

#define mat4equal(m1, m2, msg) for(int i = 0; i < 4; i++) { for(int j = 0; j < 4; j++) { DBC_ASSERT(dbc_cmpfEpsilon(m1[i][j], m2[i][j], test_epsilon), msg); } }

void basicVec3() {
    vec3 v1 = randv3();
    auto v2 = glmvec3(v1);

    DBC_ASSERT(vec3equal(v1, v2), "GLM conversion not working");

    vec3 v3 = randv3();
    auto v4 = glmvec3(v3);

    vec3 sum1;
    dbc_vec3Add(sum1, v1, v3);
    auto sum2 = v2 + v4;

    DBC_ASSERT(vec3equal(sum1, sum2), "Addition not working");

    vec3 sub1;
    dbc_vec3Sub(sub1, v1, v3);
    auto sub2 = v2 - v4;

    DBC_ASSERT(vec3equal(sub1, sub2), "Subtraction not working");

    float dot1 = dbc_vec3Dot(v1, v3);
    float dot2 = glm::dot(v2, v4);

    DBC_ASSERT(dbc_cmpf(dot1, dot2), "Dot not working");

    vec3 cross1;
    dbc_vec3Cross(cross1, v1, v3);
    auto cross2 = glm::cross(v2, v4);

    DBC_ASSERT(vec3equal(cross1, cross2), "Cross not working");
}

void basicMat4() {
    mat4 m1 = {
        { 0, 1, 2, 3 },
        { 4, 5, 6, 7 },
        { 8, 9, 10, 11 },
        { 12, 13, 14, 15 }
    };

    glm::mat4 m2 = {
        { 0, 1, 2, 3 },
        { 4, 5, 6, 7 },
        { 8, 9, 10, 11 },
        { 12, 13, 14, 15 }
    };

    for(int i = 0; i < 4; i++) {
        for(int j = 0; j < 4; j++) {
            DBC_ASSERT(dbc_cmpf(m1[i][j], m2[i][j]), "Major ordering doesn't match");
        }
    }

    glm::mat4 m3 = glmmat4(m1);

    for(int i = 0; i < 4; i++) {
        for(int j = 0; j < 4; j++) {
            DBC_ASSERT(dbc_cmpf(m1[i][j], m3[i][j]), "Mat4 copying doesn't work");
        }
    }

    mat4equal(m1, m2, "Mat4 equality checking doesn't work");

    mat4 m4 = randmat4();
    mat4 m5 = randmat4();

    glm::mat4 m6 = glmmat4(m4);
    glm::mat4 m7 = glmmat4(m5);

    mat4 mul1;
    dbc_mat4Mul(mul1, m4, m5);
    glm::mat4 mul2 = m6 * m7;

    glm::mat4 m8 = m6;
    m8 *= m7;

    mat4 m9;
    dbc_mat4Dup(m9, m4);
    dbc_mat4MulInPlace(m9, m5);

    mat4equal(mul1, mul2, "Mat4 multiplication doesn't work");
}

void mat4Perspective() {
    float fovy = dbc_mersennef32(&mt);
    float aspect = dbc_mersennef32(&mt);
    float near = dbc_mersennef32(&mt);
    float far = near * 100;

    mat4 pers1;
    dbc_mat4Perspective(pers1, fovy, aspect, near, far);

    glm::mat4 pers2 = glm::perspective(fovy, aspect, near, far);

    mat4equal(pers1, pers2, "Perspective matrix not working");
}

void mat4Lookat() {
    vec3 pos = randv3();
    vec3 target = randv3();
    vec3 up = randv3();

    mat4 look1;
    dbc_mat4Lookat(look1, pos, target, up);

    auto p2 = glmvec3(pos);
    auto t2 = glmvec3(target);
    auto u2 = glmvec3(up);

    auto look2 = glm::lookAt(p2, t2, u2);

    mat4equal(look1, look2, "LookAt matrix not working")
}

void mat4Ortho() {
    float w = 100.0f, h = 100.0f, f = 1000.0f;

    mat4 ortho1;
    dbc_mat4Ortho(
        ortho1,
        0.0f,
        w,
        0.0f,
        h,
        0.0f,
        f
    );

    glm::mat4 ortho2 = glm::ortho(0.0f, w, 0.0f, h, 0.0f, f);

    mat4equal(ortho1, ortho2, "Orthographic matrix not working");
}

int main(int argc, char** argv) {
    dbc_init(argc, argv);

    uint64_t stamp = dbc_timestamp();
    uint32_t seed = (uint32_t)(stamp & UINT32_MAX);
    dbc_mersenneSeed(&mt, seed);

    basicVec3();
    basicMat4();
    mat4Perspective();
    mat4Lookat();
    mat4Ortho();

    dbc_deinit();
    return 0;
}
#endif