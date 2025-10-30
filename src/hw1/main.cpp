#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <stb/stb_image.h>
#include <stb/stb_image_write.h>

#include "Triangle.h"
#include "rasterizer.h"

#include <iostream>
#include <algorithm>

constexpr double MY_PI = 3.1415926;

glm::aligned_mat4 get_view_matrix(glm::aligned_vec3 eye_pos)
{
    glm::aligned_mat4 view = glm::lookAt(eye_pos, glm::aligned_vec3(0, 0, 0), glm::aligned_vec3(0, 1, 0));
    return view;
}

glm::aligned_mat4 get_model_matrix(float rotation_angle)
{
    glm::aligned_mat4 model = glm::identity<glm::aligned_mat4>();
    model = glm::rotate(model, glm::radians(rotation_angle), glm::aligned_vec3(0, 0, 1));
    return model;
}

glm::aligned_mat4 get_projection_matrix(float eye_fov, float aspect_ratio, float zNear, float zFar)
{
    glm::aligned_mat4 projection = glm::identity<glm::aligned_mat4>();
    projection = glm::perspective(glm::radians(eye_fov), aspect_ratio, zNear, zFar);
    return projection;
}

int main(int argc, const char **argv)
{
    float angle = 0;
    bool command_line = false;
    std::string filename = "output.png";

    // 命令行参数处理
    if (argc >= 3)
    {
        command_line = true;
        angle = std::stof(argv[2]);
        if (argc == 4)
        {
            filename = std::string(argv[3]);
        }
    }

    // 初始化 GLFW
    if (!glfwInit())
    {
        return -1;
    }

    GLFWwindow *window = glfwCreateWindow(512, 512, "Rasterizer", NULL, NULL);
    if (!window)
    {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    // 初始化 Glad
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        return -1;
    }

    // 你的渲染器初始化
    Rasterizer::Rasterizer r(512, 512);
    glm::aligned_vec3 eye_pos = {0, 0, 5};
    std::vector<glm::aligned_vec3> pos{{2, 0, 0}, {0, 2, 0}, {-2, 0, 0}};
    std::vector<glm::aligned_ivec3> ind{{0, 1, 2}};
    auto pos_id = r.load_positions(pos);
    auto ind_id = r.load_indices(ind);

    if (command_line)
    {
        // 命令行模式：渲染一帧并保存
        r.clear(Rasterizer::Buffers::Color | Rasterizer::Buffers::Depth);
        r.set_model(get_model_matrix(angle));
        r.set_view(get_view_matrix(eye_pos));
        r.set_projection(get_projection_matrix(45, 1, 0.1, 50));
        r.draw(pos_id, ind_id, Rasterizer::Primitive::Triangle);

        std::vector<unsigned char> img;
        img.reserve(512 * 512 * 3);
        for (auto &pix : r.frame_buffer())
        {
            unsigned char rr = static_cast<unsigned char>(std::clamp(pix.r, 0.0f, 1.0f) * 255.0f);
            unsigned char gg = static_cast<unsigned char>(std::clamp(pix.g, 0.0f, 1.0f) * 255.0f);
            unsigned char bb = static_cast<unsigned char>(std::clamp(pix.b, 0.0f, 1.0f) * 255.0f);
            img.push_back(rr);
            img.push_back(gg);
            img.push_back(bb);
        }
        stbi_write_png(filename.c_str(), 512, 512, 3, img.data(), 512 * 3);

        glfwTerminate();
        return 0;
    }

    // 在 while 之前创建 OpenGL 纹理
    // 创建显示用的着色器（vertex + fragment）
    const char *vs_src = R"(
#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aTex;
out vec2 TexCoord;
void main() {
    TexCoord = aTex;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)";

    const char *fs_src = R"(
#version 330 core
out vec4 FragColor;
in vec2 TexCoord;
uniform sampler2D screenTex;
void main() {
    FragColor = texture(screenTex, TexCoord);
}
)";

    auto compile_shader = [](GLenum type, const char *src)
    {
        GLuint s = glCreateShader(type);
        glShaderSource(s, 1, &src, nullptr);
        glCompileShader(s);
        return s;
    };

    GLuint vs = compile_shader(GL_VERTEX_SHADER, vs_src);
    GLuint fs = compile_shader(GL_FRAGMENT_SHADER, fs_src);
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);

    // 顶点数据（全屏矩形）
    float quadVertices[] = {
        // positions   // texcoords
        -1.0f, -1.0f, 0.0f, 0.0f,
        1.0f, -1.0f, 1.0f, 0.0f,
        1.0f, 1.0f, 1.0f, 1.0f,
        -1.0f, 1.0f, 0.0f, 1.0f};
    unsigned int indices[] = {0, 1, 2, 2, 3, 0};

    GLuint VAO, VBO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    // 创建纹理
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // 交互模式
    while (!glfwWindowShouldClose(window))
    {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // 软件光栅化绘制
        r.clear(Rasterizer::Buffers::Color | Rasterizer::Buffers::Depth);
        r.set_model(get_model_matrix(angle));
        r.set_view(get_view_matrix(eye_pos));
        r.set_projection(get_projection_matrix(45, 1, 0.1, 50));
        r.draw(pos_id, ind_id, Rasterizer::Primitive::Triangle);

        // 上传软件光栅化的结果
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 512, 512, 0,
                     GL_RGB, GL_FLOAT, r.frame_buffer().data());

        // 绘制到屏幕
        glUseProgram(prog);
        glBindVertexArray(VAO);
        glBindTexture(GL_TEXTURE_2D, tex);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        // 键盘输入
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
            angle += 10;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
            angle -= 10;
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            break;

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}