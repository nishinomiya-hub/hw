#include "Triangle.h"

#include <algorithm>
Triangle::Triangle()
{
    for (int i = 0; i < 3; i++)
    {
        color[i] = glm::aligned_vec3(0.0f);
        normal[i] = glm::aligned_vec3(0.0f);
        texcoord[i] = glm::aligned_vec2(0.0f);
        vertex[i] = glm::aligned_vec3(0.0f);
    }
}

void Triangle::setVertex(int index, glm::aligned_vec3 v)
{
    vertex[index] = v;
}

void Triangle::setColor(int index, glm::aligned_vec3 c)
{
    c = c /255.0f;
    color[index] = glm::clamp(c, 0.0f, 1.0f);
}

void Triangle::setColor(int index, float r, float g, float b)
{
    r = r /255.0f; g = g /255.0f; b = b /255.0f;
    r = std::clamp(r, 0.0f, 1.0f); g = std::clamp(g, 0.0f, 1.0f); b = std::clamp(b, 0.0f, 1.0f);
    color[index] = glm::aligned_vec3(r, g, b);
}

void Triangle::setNormal(int index, glm::aligned_vec3 n)
{
    normal[index] = n;
}

void Triangle::setTexCoord(int index, glm::aligned_vec2 uv)
{
    texcoord[index] = uv;
}

void Triangle::setTexCoord(int index, float u, float v)
{
    texcoord[index] = glm::aligned_vec2(u, v);
}

std::array<glm::aligned_vec4, 3> Triangle::toVec4() const
{
    std::array<glm::aligned_vec4, 3> result;
    std::transform(std::begin(vertex), std::end(vertex), std::begin(result), [](const glm::aligned_vec3 &v) { return glm::aligned_vec4(v, 1.0f); });
    return result;
}
