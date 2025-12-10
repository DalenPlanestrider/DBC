#version 450

layout(location = 0) in vec4 fragColor;
layout(location = 1) in vec2 texCoord;
layout(location = 2) in vec2 fragPos;

layout(location = 0) out vec4 outputColor;

layout(set = 2, binding = 1) uniform sampler2D texture0;

layout(push_constant) uniform Object {
    vec4 color;           // r, g, b, a
    vec4 screenExtent;    // x, y, w, h
    vec4 texSliceParams;     // left, right, top, bottom borders (in texture space pixels)
    vec4 coordSliceParams;   // left, right, top, bottom borders (in screen space pixels)
} object;


/*
       L          R
tl 0   |  tc 1    | tr 2
-------|----------|----     T
left 3 | center 4 | right 5
-------|----------|----     B
bl 6   | bc 7     | br 8
*/



vec2 texTopLeft() {
    // Size in the texture, in texels
    vec2 baseTLSize = vec2(object.texSliceParams.x, object.texSliceParams.z);

    // Size in pixels of the region
    vec2 targetSize = vec2(object.coordSliceParams.x, object.coordSliceParams.z);

    vec2 scaleFactor = targetSize / baseTLSize;

    return texCoord * scaleFactor;
}

vec2 texTopCenter() {
    vec2 baseTCSize = vec2(object.texSliceParams.y - object.texSliceParams.x, object.texSliceParams.z);

    float texXStart = object.texSliceParams.x;
    float coordXStart = object.coordSliceParams.x;
    float regionPos = fragPos.x - coordXStart;

    return vec2(
        texXStart + mod(regionPos, baseTCSize.x),
        fragPos.y
    );
}

vec2 texTopRight() {
    vec2 baseTexSize = textureSize(texture0, 0);
    vec2 baseTRSize = vec2(baseTexSize.x - object.texSliceParams.y, object.texSliceParams.x);

    vec2 targetSize = vec2(
        object.screenExtent.z - object.coordSliceParams.y,
        object.coordSliceParams.z
    );

    vec2 scaleFactor = targetSize / baseTRSize;

    return vec2(0, 0);
}

void main() {
    int slice = -1;

    if (fragPos.x < object.coordSliceParams.x) { // Less than L
        if (fragPos.y < object.coordSliceParams.z) { // Less than T, so tl
            slice = 0;
        }
        else if (fragPos.y < object.coordSliceParams.w) { // Less than B, so left
            slice = 3;
        }
        else { // bl
            slice = 6;
        }
    }
    else if (fragPos.x < object.coordSliceParams.y) { // Less than R, so C
        if (fragPos.y < object.coordSliceParams.z) { // Less than T, so tc
            slice = 1;
        }
        else if (fragPos.y < object.coordSliceParams.w) { // Less than B, so center
            slice = 4;
        }
        else { // bc
            slice = 7;
        }
    }
    else { // R
        if (fragPos.y < object.coordSliceParams.z) { // Less than T, so tr
            slice = 2;
        }
        else if (fragPos.y < object.coordSliceParams.w) { // Less than B, so right
            slice = 5;
        }
        else { // br
            slice = 8;
        }
    }

    vec2 texPos;
    switch(slice) {
        case 0: texPos = texTopLeft(); break;
        default:
            texPos = vec2(0, 0);
    }

    outputColor = texture(texture0, texPos) * fragColor;
}