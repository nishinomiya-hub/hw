#pragma once

#include "Triangle.h"

#include <map>
#include <vector>

namespace Rasterizer {
    
    enum class Buffers{
        Color = 1,
        Depth = 2,
    };

    inline Buffers operator|(Buffers a, Buffers b) {
        return static_cast<Buffers>(static_cast<int>(a) | static_cast<int>(b));
    }
    inline Buffers operator& (Buffers a, Buffers b)
    {
        return static_cast<Buffers>(static_cast<int>(a) & static_cast<int>(b));
    }

    enum class Primitive{
        Line,
        Triangle 
    };
    struct pos_buf_id
    {
        /* data */
        int pos_id = 0;
    };
    struct ind_buf_id
    {
        /* data */
        int ind_id = 0;
    };

    class Rasterizer
    { 
    private:
        int width, height;
        glm::aligned_mat4 model;
        glm::aligned_mat4 view;
        glm::aligned_mat4 projection;

        std::map<int, std::vector<glm::aligned_vec3>> pos_buf;
        std::map<int, std::vector<glm::aligned_ivec3>> ind_buf;

        std::vector<glm::aligned_vec3> frame_buf;
        std::vector<float> depth_buf;

        int next_id = 0;
    public:
        Rasterizer(int w, int h);
        pos_buf_id load_positions(std::vector<glm::aligned_vec3> &pos);
        ind_buf_id load_indices(std::vector<glm::aligned_ivec3> &ind);

        void set_model(const glm::aligned_mat4 &m);
        void set_view(const glm::aligned_mat4 &v);
        void set_projection(const glm::aligned_mat4 &p);

        void set_pixel(glm::aligned_vec3 &p, glm::aligned_vec3 &c);

        void clear(Buffers buff);
        void draw(pos_buf_id pos_buffer, ind_buf_id ind_buffer, Primitive type);

        std::vector<glm::aligned_vec3> &frame_buffer() { return frame_buf; }

    private:
        void draw_line(glm::aligned_vec3 p0, glm::aligned_vec3 p1);
        void rasterize_wireframe(const Triangle &t);

        int get_index(int x, int y);
        int get_next_id();
    };
    
    
}