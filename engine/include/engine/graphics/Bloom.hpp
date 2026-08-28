#ifndef BLOOM_HPP
#define BLOOM_HPP

#include <cstdint>

namespace engine::graphics {

class Bloom {
public:
    void initialize(int width, int height);

    void destroy();

    void begin_scene_capture();

    void end_scene_capture();

    void bind_pingpong_framebuffer(int index);

    void bind_default_framebuffer();

    void bind_bright_texture(int texture_unit);

    void bind_scene_texture(int texture_unit);

    void bind_pingpong_texture(int index, int texture_unit);

    void draw_quad();

private:
    int m_width{0};
    int m_height{0};

    uint32_t m_hdr_fbo{0};
    uint32_t m_scene_color_texture{0};
    uint32_t m_bright_color_texture{0};
    uint32_t m_depth_rbo{0};

    uint32_t m_pingpong_fbo[2]{0, 0};
    uint32_t m_pingpong_texture[2]{0, 0};

    uint32_t m_quad_vao{0};
    uint32_t m_quad_vbo{0};
};

}// namespace engine::graphics

#endif//BLOOM_HPP