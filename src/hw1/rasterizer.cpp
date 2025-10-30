#include "rasterizer.h"
#include <stdexcept>

namespace Rasterizer
{
    Rasterizer::Rasterizer(int w, int h) : width(w), height(h)
    {
        frame_buf.resize(w * h);
        depth_buf.resize(w * h);
    }

    pos_buf_id Rasterizer::load_positions(std::vector<glm::aligned_vec3> &pos)
    {
        int id = get_next_id();
        pos_buf.emplace(id, pos);
        return pos_buf_id{id};
    }

    ind_buf_id Rasterizer::load_indices(std::vector<glm::aligned_ivec3> &ind)
    {
        int id = get_next_id();
        ind_buf.emplace(id, ind);
        return ind_buf_id{id};
    }

    void Rasterizer::set_model(const glm::aligned_mat4 &m)
    {
        model = m;
    }

    void Rasterizer::set_view(const glm::aligned_mat4 &v)
    {
        view = v;
    }

    void Rasterizer::set_projection(const glm::aligned_mat4 &p)
    {
        projection = p;
    }

    void Rasterizer::set_pixel(glm::aligned_vec3 &p, glm::aligned_vec3 &c)
    {
        p = glm::clamp(p, glm::aligned_vec3(0), glm::aligned_vec3(width-1, height-1, 1.0));
        int index = get_index(p.x, p.y);
        frame_buf[index] = c;
    }

    void Rasterizer::clear(Buffers buff)
    {
        if ((buff & Buffers::Color) == Buffers::Color)
            std::fill(frame_buf.begin(), frame_buf.end(), glm::aligned_vec3(0));
        if ((buff & Buffers::Depth) == Buffers::Depth)
            std::fill(depth_buf.begin(), depth_buf.end(), std::numeric_limits<float>::infinity());
    }

    void Rasterizer::draw(pos_buf_id pos_buffer, ind_buf_id ind_buffer, Primitive type)
    {
        if (type != Primitive::Triangle)
            throw std::runtime_error("Only triangle primitive is supported");

        auto &buf = pos_buf[pos_buffer.pos_id];
        auto &ind = ind_buf[ind_buffer.ind_id];

        float f1 = (100 - 0.1) / 2.0; // 深度缩放因子
        float f2 = (100 + 0.1) / 2.0; // 深度偏移因子
        glm::aligned_mat4 mvp = projection * view * model;
        for (auto &i : ind)
        {
            Triangle t;
            glm::aligned_vec4 v[] = {
                mvp * glm::aligned_vec4(buf[i[0]], 1.f),
                mvp * glm::aligned_vec4(buf[i[1]], 1.f),
                mvp * glm::aligned_vec4(buf[i[2]], 1.f)};

            for (auto &vec : v)
            {
                vec /= vec.w;
            }
            for (auto &vert : v)
            {
                vert.x = 0.5 * width * (vert.x + 1.0);  // 从[-1,1]映射到[0,width]
                vert.y = 0.5 * height * (vert.y + 1.0); // 从[-1,1]映射到[0,height]
                vert.z = vert.z * f1 + f2;              // 深度值映射
            }
            for (int j = 0; j < 3; j++)
            {
                t.setVertex(j, glm::aligned_vec3(v[j].x, v[j].y, v[j].z));
            }

            t.setColor(0, glm::aligned_vec3(255.f, 0.f, 0.f));
            t.setColor(1, glm::aligned_vec3(0.f, 255.f, 0.f));
            t.setColor(2, glm::aligned_vec3(0.f, 0.f, 255.f));

            rasterize_wireframe(t);
        }
    }

    // bresenham
    void Rasterizer::draw_line(glm::aligned_vec3 p0, glm::aligned_vec3 p1)
    {
        int x1 = p0.x;
        int y1 = p0.y;
        int x2 = p1.x;
        int y2 = p1.y;

        glm::aligned_vec3 line_color = glm::aligned_vec3(255.f);

        int x, y, dx, dy, dx1, dy1, px, py, xe, ye, i;

        dx = x2 - x1;
        dy = y2 - y1;

        dx1 = fabs(dx);
        dy1 = fabs(dy);
        px = 2 * dy1 - dx1;
        py = 2 * dx1 - dy1;

        if (dy1 <= dx1)
        {
            if (dx >= 0)
            {
                x = x1;
                y = y1;
                xe = x2;
            }
            else
            {
                x = x2;
                y = y2;
                xe = x1;
            }
            glm::aligned_vec3 point = glm::aligned_vec3(x, y, 1.0f);
            set_pixel(point, line_color);
            for (i = 0; x < xe; i++)
            {
                x = x + 1;
                if (px < 0)
                {
                    px = px + 2 * dy1;
                }
                else
                {
                    if ((dx < 0 && dy < 0) || (dx > 0 && dy > 0))
                    {
                        y = y + 1;
                    }
                    else
                    {
                        y = y - 1;
                    }
                    px = px + 2 * (dy1 - dx1);
                }
                //            delay(0);
                point = glm::aligned_vec3(x, y, 1.0f);
                set_pixel(point, line_color);
            }
        }
        else
        {
            if (dy >= 0)
            {
                x = x1;
                y = y1;
                ye = y2;
            }
            else
            {
                x = x2;
                y = y2;
                ye = y1;
            }
            glm::aligned_vec3 point = glm::aligned_vec3(x, y, 1.0f);
            set_pixel(point, line_color);
            for (i = 0; y < ye; i++)
            {
                y = y + 1;
                if (py <= 0)
                {
                    py = py + 2 * dx1;
                }
                else
                {
                    if ((dx < 0 && dy < 0) || (dx > 0 && dy > 0))
                    {
                        x = x + 1;
                    }
                    else
                    {
                        x = x - 1;
                    }
                    py = py + 2 * (dx1 - dy1);
                }
                //            delay(0);
                point = glm::aligned_vec3(x, y, 1.0f);
                set_pixel(point, line_color);
            }
        }
    }

    void Rasterizer::rasterize_wireframe(const Triangle &t)
    {
        draw_line(t.c(), t.a());
        draw_line(t.c(), t.b());
        draw_line(t.b(), t.a());
    }

    int Rasterizer::get_index(int x, int y)
    {
        return y * width + x;
    }

    int Rasterizer::get_next_id()
    {
        return next_id++;
    }
}