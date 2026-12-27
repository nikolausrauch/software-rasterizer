#pragma once

#include "buffer.h"
#include "program.h"
#include "framebuffer.h"

#include "math/utility.h"
#include "math/rectangle.h"

#include "detail/test_member.h"
#include "detail/tuple_helper.h"

#include <cassert>

struct Renderer
{
    /* rasterizer options */
    struct Options
    {
        Rectf viewport;
        bool culling;
        bool wireframe;
    };


    Renderer(unsigned int width, unsigned int height);

    DefaultFramebuffer& framebuffer();
    Options& options();



    template<typename Vertex, typename Varying, typename Uniforms>
    void draw(const Program<Vertex, Varying, Uniforms>& program, const struct Buffer<Vertex>& buffer)
    {
        draw(program, buffer, m_framebuffer, m_options);
    }

    template<typename Vertex, typename Varying, typename Uniforms, typename Indx>
    void draw(const Program<Vertex, Varying, Uniforms>& program, const struct BufferIndexed<Vertex, Indx>& buffer)
    {
        draw(program, buffer, m_framebuffer, m_options);
    }

    template<typename Vertex, typename Varying, typename Uniforms, typename... Targets>
    void draw(const Program<Vertex, Varying, Uniforms, Framebuffer<Targets...>>& program, const struct Buffer<Vertex>& buffer, Framebuffer<Targets...>& fb)
    {
        draw(program, buffer, fb, m_options);
    }

    template<typename Vertex, typename Varying, typename Uniforms, typename Indx, typename... Targets>
    void draw(const Program<Vertex, Varying, Uniforms, Framebuffer<Targets...>>& program, const struct BufferIndexed<Vertex, Indx>& buffer, Framebuffer<Targets...>& fb)
    {
        draw(program, buffer, fb, m_options);
    }

    template<typename Vertex, typename Varying, typename Uniforms, typename... Targets>
    void draw(const Program<Vertex, Varying, Uniforms, Framebuffer<Targets...>>& program, const struct Buffer<Vertex>& buffer, Framebuffer<Targets...>& fb, const Options& options)
    {
        assert(program.m_vertShader);
        assert(program.m_fragShader);

        std::vector<Varying> pipeline_data(buffer.vertices.size());
        process_vertices(buffer.vertices, pipeline_data, program, options);

        switch(buffer.primitive)
        {
        case ePrimitive::TRIANGLES: options.wireframe ? draw_triangles_wireframe(pipeline_data, program, fb, options)
                                                      : draw_triangles(pipeline_data, program, fb, options);
            break;
        case ePrimitive::LINES: draw_lines(pipeline_data, program, fb, options);
            break;
        default: break;
        }
    }

    template<typename Vertex, typename Varying, typename Uniforms, typename Indx, typename... Targets>
    void draw(const Program<Vertex, Varying, Uniforms, Framebuffer<Targets...>>& program, const struct BufferIndexed<Vertex, Indx>& buffer, Framebuffer<Targets...>& fb, const Options& options)
    {
        assert(program.m_vertShader);
        assert(program.m_fragShader);

        std::vector<Varying> pipeline_data(buffer.vertices.size());
        process_vertices(buffer.vertices, pipeline_data, program, options);

        switch(buffer.primitive)
        {
        case ePrimitive::TRIANGLES: options.wireframe ? draw_triangles_wireframe(pipeline_data, buffer.indices, program, fb, options)
                                                      : draw_triangles(pipeline_data, buffer.indices, program, fb, options);
            break;
        case ePrimitive::LINES: draw_lines(pipeline_data, buffer.indices, program, fb, options);
            break;
        default: break;
        }
    }


private:
    template<typename Vertex, typename Varying, typename Uniforms, typename... Targets>
    void process_vertices(const std::vector<Vertex>& vertices, std::vector<Varying>& out, const Program<Vertex, Varying, Uniforms, Framebuffer<Targets...>>& program, const Options& options)
    {
        for(unsigned int i = 0; i < vertices.size(); i++)
        {
            program.m_vertShader(program.m_uniforms, vertices[i], out[i]);
            post_process_vertices(out[i], options);
        }
    }

    template<typename Varying>
    void post_process_vertices(Varying& out, const Options& options)
    {
        // perspective divide
        out.position.w = 1.0f / out.position.w;
        out.position.x *= out.position.w;
        out.position.y *= out.position.w;
        out.position.z *= out.position.w;

        // screen space (viewport mapping)
        out.position.x = options.viewport.min.x + (out.position.x + 1.0f) / 2.0f * (options.viewport.max.x - options.viewport.min.x);
        out.position.y = options.viewport.min.y + (out.position.y + 1.0f) / 2.0f * (options.viewport.max.y - options.viewport.min.y);
    }

    template<typename Vertex, typename Varying, typename Uniforms, typename... Targets>
    void draw_triangles(const std::vector<Varying>& in, const Program<Vertex, Varying, Uniforms, Framebuffer<Targets...>>& program, Framebuffer<Targets...>& fb, const Options& options)
    {
        for(unsigned int i = 0; i < in.size() / 3; i++)
        {
            draw_triangle(in[i*3 + 0], in[i*3 + 1], in[i*3 + 2], program, fb, options);
        }
    }

    template<typename Vertex, typename Varying, typename Uniforms,  typename... Targets>
    void draw_triangles_wireframe(const std::vector<Varying>& in, const Program<Vertex, Varying, Uniforms, Framebuffer<Targets...>>& program, Framebuffer<Targets...>& fb, const Options& options)
    {
        for(unsigned int i = 0; i < in.size() / 3; i++)
        {
            draw_line(in[i*3 + 0], in[i*3 + 1], program, fb, options);
            draw_line(in[i*3 + 1], in[i*3 + 2], program, fb, options);
            draw_line(in[i*3 + 2], in[i*3 + 0], program, fb, options);
        }
    }

    template<typename Vertex, typename Varying, typename Uniforms, typename Indx,  typename... Targets>
    void draw_triangles(const std::vector<Varying>& in, const std::vector<Indx>& indices, const Program<Vertex, Varying, Uniforms, Framebuffer<Targets...>>& program, Framebuffer<Targets...>& fb, const Options& options)
    {
        for(unsigned int i = 0; i < indices.size() / 3; i++)
        {
            draw_triangle(in[ indices[i*3 + 0] ], in[ indices[i*3 + 1] ], in[ indices[i*3 + 2] ], program, fb, options);
        }
    }

    template<typename Vertex, typename Varying, typename Uniforms, typename Indx,  typename... Targets>
    void draw_triangles_wireframe(const std::vector<Varying>& in, const std::vector<Indx>& indices, const Program<Vertex, Varying, Uniforms, Framebuffer<Targets...>>& program, Framebuffer<Targets...>& fb, const Options& options)
    {
        for(unsigned int i = 0; i < indices.size() / 3; i++)
        {
            draw_line(in[ indices[i*3 + 0] ], in[ indices[i*3 + 1] ], program, fb, options);
            draw_line(in[ indices[i*3 + 1] ], in[ indices[i*3 + 2] ], program, fb, options);
            draw_line(in[ indices[i*3 + 2] ], in[ indices[i*3 + 0] ], program, fb, options);
        }
    }

    template<typename Vertex, typename Varying, typename Uniforms, typename... Targets>
    void draw_triangle(const Varying& v_0, const Varying& v_1, const Varying& v_2, const Program<Vertex, Varying, Uniforms, Framebuffer<Targets...>>& program, Framebuffer<Targets...>& fb, const Options& options)
    {
        const Vec2 a(v_0.position);
        const Vec2 e0 = Vec2(v_1.position) - a;
        const Vec2 e1 = Vec2(v_2.position) - a;
        const float D = e0.x * e1.y - e1.x * e0.y;

        if(options.culling && D < 0.0f) return;
        if(D == 0.0f) return;

        Recti bbox(v_0.position, v_1.position, v_2.position);
        bbox.clamp(options.viewport, 0, -1);

        if(bbox.min.x > bbox.max.x || bbox.min.y > bbox.max.y) return;

        const float sign = (D > 0.0f) ? 1.0f : -1.0f;
        const float sD = D * sign;
        const float inv_sD = 1.0f / sD;
        const float se0x = e0.x * sign;
        const float se0y = e0.y * sign;
        const float se1x = e1.x * sign;
        const float se1y = e1.y * sign;

        const float z0 = v_0.position.z;
        const float z1 = v_1.position.z;
        const float z2 = v_2.position.z;
        const float w0 = v_0.position.w;
        const float w1 = v_1.position.w;
        const float w2 = v_2.position.w;

        for(int y = bbox.min.y; y <= bbox.max.y; y++)
        {
            const float py = (y + 0.5f) - a.y;
            const float ev_y = se1x * py;
            const float ew_y = se0x * py;

            Depth* depth_row = nullptr;
            if constexpr (Framebuffer<Targets...>::has_depth)
            {
                auto& depth_tex = fb.depth();
                assert(y >= 0 && y < depth_tex.height());
                assert(bbox.min.x >= 0 && bbox.max.x < depth_tex.width());
                depth_row = depth_tex.ptr() + y * depth_tex.width();
            }

            RGBA8* color_row = nullptr;
            if constexpr (std::is_same_v<Framebuffer<Targets...>, DefaultFramebuffer>)
            {
                auto& color_tex = fb.color();
                assert(y >= 0 && y < color_tex.height());
                assert(bbox.min.x >= 0 && bbox.max.x < color_tex.width());
                color_row = color_tex.ptr() + y * color_tex.width();
            }

            for(int x = bbox.min.x; x <= bbox.max.x; x++)
            {
                const float px = (x + 0.5f) - a.x;
                const float ev = px * se1y - ev_y;
                const float ew = ew_y - px * se0y;
                if(ev < 0.0f || ew < 0.0f || ev + ew > sD || std::isnan(ev)) continue;

                const float bc_y = ev * inv_sD;
                const float bc_z = ew * inv_sD;
                const float bc_x = 1.0f - bc_y - bc_z;

                /* linear interpolate in screen space */
                float z = bc_x * z0 + bc_y * z1 + bc_z * z2;
                z = z * 0.5f + 0.5f;

                /* TODO: clipping should happen earlier */
                if(0.0f > z || z > 1.0f) continue;

                /* early depth test */
                if constexpr (Framebuffer<Targets...>::has_depth)
                {
                    if(z > depth_row[x]) continue;
                    depth_row[x] = z;
                }

                /* perspective correction of barycentric coordinates */
                const float pw0 = bc_x * w0;
                const float pw1 = bc_y * w1;
                const float pw2 = bc_z * w2;
                const float inv_w = 1.0f / (pw0 + pw1 + pw2);
                const Vec3 bc(pw0 * inv_w, pw1 * inv_w, pw2 * inv_w);

                /* interpolate fragment data */
                Varying inter;
                interpolate_frag_data(bc, v_0, v_1, v_2, inter);

                /* call fragment shader, TODO: unecessary complicated to have two different function definitions? */
                if constexpr (std::is_same_v<Framebuffer<Targets...>, DefaultFramebuffer>)
                {
                    Vec4 fragColor(0, 0, 0, 0);
                    program.m_fragShader(program.m_uniforms, inter, fragColor);

                    color_row[x] = RGBA8( max( min(fragColor, 1.0), 0.0) * 255 );
                }
                else
                {
                    auto targets = fb.targets(x, y);
                    program.m_fragShader(program.m_uniforms, inter, targets);
                }
            }
        }
    }

    template<typename Vertex, typename Varying, typename Uniforms, typename... Targets>
    void draw_lines(const std::vector<Varying>& in, const Program<Vertex, Varying, Uniforms, Framebuffer<Targets...>>& program, Framebuffer<Targets...>& fb, const Options& options)
    {
        for(unsigned int i = 0; i < in.size() / 2; i++)
        {
            draw_line(in[i*2 + 0], in[i*2 + 1], program, fb, options);
        }
    }

    template<typename Vertex, typename Varying, typename Uniforms, typename Indx, typename... Targets>
    void draw_lines(const std::vector<Varying>& in, const std::vector<Indx>& indices, const Program<Vertex, Varying, Uniforms, Framebuffer<Targets...>>& program, Framebuffer<Targets...>& fb, const Options& options)
    {
        for(unsigned int i = 0; i < indices.size() / 2; i++)
        {
            draw_line(in[ indices[i*2 + 0] ], in[ indices[i*2 + 1] ], program, fb, options);
        }
    }

    template<typename Vertex, typename Varying, typename Uniforms, typename... Targets>
    void draw_line(const Varying& v_0, const Varying& v_1, const Program<Vertex, Varying, Uniforms, Framebuffer<Targets...>>& program, Framebuffer<Targets...>& fb, const Options& options)
    {
        /* clamp to viewport */
        auto v0 = clamp(options.viewport, Vec2(v_0.position), 0.0f, -1.0f);
        auto v1 = clamp(options.viewport, Vec2(v_1.position), 0.0f, -1.0f);

        /* rasterize line and iterate fragments */
        Vec2i r0 = v0;
        Vec2i r1 = v1;

        Vec2i step( r0.x < r1.x ? 1 : -1, r0.y < r1.y ? 1 : -1 );
        Vec2i delta( std::abs(r1.x - r0.x), -std::abs(r1.y - r0.y) );
        int err = delta.x + delta.y;
        int err2 = 2 * err;

        for(;r0 != r1; err2 = 2 * err)
        {
            Vec2i pixelCoord = r0;

            /* step to next fragment position */
            if(err2 > delta.y) { err += delta.y; r0.x += step.x; }
            if(err2 < delta.x) { err += delta.x; r0.y += step.y; }

            /* linear interpolate in screen space */
            Vec2 fragCoord = Vec2(pixelCoord.x + 0.5f, pixelCoord.y + 0.5f);
            auto ic = linear(Vec2(v_0.position), Vec2(v_1.position), fragCoord);

            float w = ic.x * v_0.position.w + ic.y * v_1.position.w;
            float z = ic.x * v_0.position.z + ic.y * v_1.position.z;
            z = z * 0.5f + 0.5f;

            /* TODO: clipping should happen earlier */
            if(0.0f > z || z > 1.0f) continue;

            /* early depth test */
            if constexpr (Framebuffer<Targets...>::has_depth)
            {
                auto& depth = fb.depth()(pixelCoord.x, pixelCoord.y);
                if(z > depth) continue;
                depth = z;
            }

            /* perspective correction of linear coordinates */
            ic.x = 1.0f / w * ic.x * v_0.position.w;
            ic.y = 1.0f / w * ic.y * v_1.position.w;

            /* interpolate fragment data */
            Varying inter;
            interpolate_frag_data(ic, v_0, v_1, inter);

            /* call fragment shader, TODO: unecessary complicated to have two different function definitions? */
            if constexpr (std::is_same_v<Framebuffer<Targets...>, DefaultFramebuffer>)
            {
                Vec4 fragColor(0, 0, 0, 0);
                program.m_fragShader(program.m_uniforms, inter, fragColor);

                fb.color()(pixelCoord.x, pixelCoord.y) = RGBA8( max( min(fragColor, 1.0), 0.0) * 255 );
            }
            else
            {
                auto targets = fb.targets(pixelCoord.x, pixelCoord.y);
                program.m_fragShader(program.m_uniforms, inter, targets);
            }
        }
    }

    template<typename Varying>
    void interpolate_frag_data(const Vec3& bc, const Varying& v_0, const Varying& v_1, const Varying& v_2, Varying& result)
    {
        #define VARYING(...) decltype(std::tie( __VA_ARGS__ )) _reflect = std::tie( __VA_ARGS__ );

        auto interpolate = [bc](const auto& x0, const auto& x1, const auto& x2, auto& res)
        {
            res = bc.x * x0 + bc.y * x1 + bc.z * x2;
        };

        detail::tuple_iter(interpolate, v_0._reflect, v_1._reflect, v_2._reflect, result._reflect);
    }

    template<typename Varying>
    void interpolate_frag_data(const Vec2& ic, const Varying& v_0, const Varying& v_1, Varying& result)
    {
        auto interpolate = [ic](const auto& x0, const auto& x1, auto& res)
        {
            res = ic.x * x0 + ic.y * x1;
        };

        detail::tuple_iter(interpolate, v_0._reflect, v_1._reflect, result._reflect);
    }

private:
    DefaultFramebuffer m_framebuffer;
    Options m_options;
};
