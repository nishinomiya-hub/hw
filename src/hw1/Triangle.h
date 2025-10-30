#pragma once

#define GLM_FORCE_ALIGNED
#define GLM_FORCE_INLINE
#define GLM_FORCE_AVX2
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_aligned.hpp>


#include <array>

class Triangle
{
public:

    glm::aligned_vec3 vertex[3];
    glm::aligned_vec3 color[3];
    glm::aligned_vec3 normal[3];
    glm::aligned_vec2 texcoord[3];

	glm::aligned_vec3 a() const {return vertex[0];}
    glm::aligned_vec3 b() const {return vertex[1];}
    glm::aligned_vec3 c() const {return vertex[2];}

	Triangle();

    void setVertex(int index, glm::aligned_vec3 v);
    void setColor(int index, glm::aligned_vec3 c);
    void setColor(int index, float r, float g, float b);
    void setNormal(int index, glm::aligned_vec3 n);
    void setTexCoord(int index, glm::aligned_vec2 uv);
    void setTexCoord(int index, float u, float v);

    std::array<glm::aligned_vec4, 3> toVec4() const;
};