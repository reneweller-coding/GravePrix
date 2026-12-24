/**
 * @file Gpu.cpp
 * @brief Uniform locations, the graphics card's clock, depth comparison (see Gpu.h).
 * @author Rene Weller
 */
#include "Gpu.h"

#include <external/glad.h>
#include <rlgl.h>

#include <cstdint>
#include <unordered_map>

namespace grave
{

namespace
{
std::unordered_map<uint64_t, int> s_uniforms;
}

int uniformAt( const Shader &s, const char *name )
{
    uint64_t key = ( (uint64_t)(uintptr_t)name << 12 ) ^ s.id;
    auto     it = s_uniforms.find( key );
    if ( it != s_uniforms.end() ) return it->second;
    return s_uniforms[key] = GetShaderLocation( s, name );
}

void forgetUniforms() { s_uniforms.clear(); }

GpuClock &gpuClock()
{
    static GpuClock c;
    return c;
}

void GpuClock::enable( bool on )
{
    m_on = on && glad_glQueryCounter && glad_glGenQueries;
    m_sum.clear();
    m_frames = 0;
    for ( size_t &u : m_used ) u = 0;
}

void GpuClock::mark( const char *step )
{
    if ( !m_on ) return;
    rlDrawRenderBatchActive();
    std::vector<Mark> &v = m_marks[m_at];
    size_t            &n = m_used[m_at];
    if ( n == v.size() )
    {
        Mark m;
        glGenQueries( 1, &m.m_query );
        v.push_back( m );
    }
    v[n].m_step = step;
    glQueryCounter( v[n].m_query, GL_TIMESTAMP );
    ++n;
    if ( step[0] ) return;
    m_at = ( m_at + 1 ) % Frames;
    collect( m_at, true );
    m_used[m_at] = 0;
}

void GpuClock::collect( size_t frame, bool wait )
{
    std::vector<Mark> &v = m_marks[frame];
    size_t             n = m_used[frame];
    if ( n < 2 || !wait ) return;
    GLuint64 last = 0;
    glGetQueryObjectui64v( v[0].m_query, GL_QUERY_RESULT, &last );
    for ( size_t k = 1; k < n; ++k )
    {
        GLuint64 now = 0;
        glGetQueryObjectui64v( v[k].m_query, GL_QUERY_RESULT, &now );
        double ms = ( now - last ) * 1e-6;
        last = now;
        std::string step = v[k - 1].m_step;
        bool        known = false;
        for ( auto &[name, sum] : m_sum )
            if ( name == step )
            {
                sum += ms;
                known = true;
            }
        if ( !known ) m_sum.push_back( { step, ms } );
    }
    ++m_frames;
}

std::vector<std::pair<std::string, double>> GpuClock::result()
{
    std::vector<std::pair<std::string, double>> r = m_sum;
    for ( auto &[name, sum] : r ) sum /= m_frames > 0 ? m_frames : 1;
    return r;
}

void compareDepth( unsigned texture )
{
    glBindTexture( GL_TEXTURE_2D, texture );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL );
    glBindTexture( GL_TEXTURE_2D, 0 );
}

namespace
{
RenderTexture2D plainTarget( int w, int h, int format, int wrap )
{
    RenderTexture2D t = {};
    t.id = rlLoadFramebuffer();
    rlEnableFramebuffer( t.id );
    t.texture.id = rlLoadTexture( nullptr, w, h, format, 1 );
    t.texture.width = w;
    t.texture.height = h;
    t.texture.format = format;
    t.texture.mipmaps = 1;
    rlFramebufferAttach( t.id, t.texture.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D, 0 );
    if ( !rlFramebufferComplete( t.id ) ) TraceLog( LOG_ERROR, "GFX: target %dx%d incomplete", w, h );
    rlDisableFramebuffer();
    SetTextureWrap( t.texture, wrap );
    SetTextureFilter( t.texture, TEXTURE_FILTER_BILINEAR );
    return t;
}
}   // namespace

RenderTexture2D floatTarget( int w, int h ) { return plainTarget( w, h, PIXELFORMAT_UNCOMPRESSED_R16, TEXTURE_WRAP_REPEAT ); }

RenderTexture2D byteTarget( int w, int h ) { return plainTarget( w, h, PIXELFORMAT_UNCOMPRESSED_GRAYSCALE, TEXTURE_WRAP_CLAMP ); }

}   // namespace grave
