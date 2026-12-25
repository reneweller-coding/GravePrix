/**
 * @file Gpu.cpp
 * @brief Uniform locations, the graphics card's clock, what a pass sees, depth comparison (see Gpu.h).
 * @author Rene Weller
 */
#include "Gpu.h"

#include <external/glad.h>
#include <raymath.h>
#include <rlgl.h>

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <unordered_map>

namespace grave
{

namespace
{
std::unordered_map<uint64_t, int> s_uniforms;

/** @brief The ball round a mesh's vertices. */
struct Ball
{
    Vector3 m_at = { 0, 0, 0 };
    float   m_r = -1.0f;   ///< < 0: unknown (its vertices are not in memory)
};
std::unordered_map<unsigned, Ball> s_balls;   ///< by the mesh's vertex array

Ball ballOf( const Mesh &m )
{
    auto it = s_balls.find( m.vaoId );
    if ( it != s_balls.end() ) return it->second;
    Ball b;
    if ( m.vertices && m.vertexCount > 0 )
    {
        Vector3 lo = { FLT_MAX, FLT_MAX, FLT_MAX }, hi = { -FLT_MAX, -FLT_MAX, -FLT_MAX };
        for ( int i = 0; i < m.vertexCount; ++i )
        {
            Vector3 p = { m.vertices[i * 3], m.vertices[i * 3 + 1], m.vertices[i * 3 + 2] };
            lo = Vector3Min( lo, p ), hi = Vector3Max( hi, p );
        }
        b.m_at = Vector3Scale( Vector3Add( lo, hi ), 0.5f );
        b.m_r = 0.0f;
        for ( int i = 0; i < m.vertexCount; ++i )
            b.m_r = std::max( b.m_r, Vector3DistanceSqr( b.m_at, { m.vertices[i * 3], m.vertices[i * 3 + 1], m.vertices[i * 3 + 2] } ) );
        b.m_r = std::sqrt( b.m_r );
    }
    return s_balls[m.vaoId] = b;
}
}

int uniformAt( const Shader &s, const char *name )
{
    uint64_t key = ( (uint64_t)(uintptr_t)name << 12 ) ^ s.id;
    auto     it = s_uniforms.find( key );
    if ( it != s_uniforms.end() ) return it->second;
    return s_uniforms[key] = GetShaderLocation( s, name );
}

void forgetUniforms() { s_uniforms.clear(); }

void Sight::add( const Matrix &q, Vector3 sun )
{
    const Vector4 x = { q.m0, q.m4, q.m8, q.m12 }, y = { q.m1, q.m5, q.m9, q.m13 }, w = { q.m3, q.m7, q.m11, q.m15 };
    auto          side = [&]( const Vector4 &a, float k ) {
        Vector3 n = { w.x + k * a.x, w.y + k * a.y, w.z + k * a.z };
        float   l = std::max( 1e-9f, Vector3Length( n ) );
        m_sides.push_back( { Vector3Scale( n, 1.0f / l ), ( w.w + k * a.w ) / l, sun } );
    };
    side( x, 1.0f ), side( x, -1.0f ), side( y, 1.0f ), side( y, -1.0f );
}

bool Sight::ball( Vector3 at, float r ) const
{
    for ( const Side &s : m_sides )
    {
        float d = Vector3DotProduct( s.m_n, at ) + s.m_d;
        if ( d >= -r ) continue;
        if ( s.m_sun.y >= -0.02f ) return false;
        // Its shadow runs from it to a little below the ground: that end may be inside.
        float far = std::max( 0.0f, at.y + r + 3.0f ) / -s.m_sun.y;
        if ( d + far * Vector3DotProduct( s.m_n, s.m_sun ) < -r - 1.0f ) return false;   // (its soft edge)
    }
    return true;
}

bool Sight::box( Vector3 lo, Vector3 hi ) const
{
    Vector3 at = Vector3Scale( Vector3Add( lo, hi ), 0.5f ), half = Vector3Scale( Vector3Subtract( hi, lo ), 0.5f );
    for ( const Side &s : m_sides )
    {
        float d = Vector3DotProduct( s.m_n, at ) + s.m_d;
        float r = std::fabs( s.m_n.x ) * half.x + std::fabs( s.m_n.y ) * half.y + std::fabs( s.m_n.z ) * half.z;
        if ( d >= -r ) continue;
        if ( s.m_sun.y >= -0.02f ) return false;
        float far = std::max( 0.0f, hi.y + 3.0f ) / -s.m_sun.y;
        if ( d + far * Vector3DotProduct( s.m_n, s.m_sun ) < -r - 1.0f ) return false;   // (its soft edge)
    }
    return true;
}

Sight &sight()
{
    static Sight s;
    return s;
}

void drawMesh( const Mesh &m, const Material &mat, const Matrix &xf )
{
    Ball b = ballOf( m );
    if ( b.m_r >= 0 )
    {
        // (a dented body or a flag moves a little in the shader)
        float big = std::sqrt( std::max( { xf.m0 * xf.m0 + xf.m1 * xf.m1 + xf.m2 * xf.m2, xf.m4 * xf.m4 + xf.m5 * xf.m5 + xf.m6 * xf.m6,
                                           xf.m8 * xf.m8 + xf.m9 * xf.m9 + xf.m10 * xf.m10 } ) );
        if ( !sight().ball( Vector3Transform( b.m_at, xf ), b.m_r * big + 0.3f ) ) return;
    }
    DrawMesh( m, mat, xf );
}

void dropMesh( const Mesh &m )
{
    s_balls.erase( m.vaoId );
    UnloadMesh( m );
}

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

void GpuTimer::begin()
{
    m_begun = false;
    if ( !glad_glQueryCounter || !glad_glGenQueries || !glad_glGetQueryObjectui64v ) return;
    m_at = ( m_at + 1 ) % Ring;
    if ( m_open[m_at] )
    {
        // The oldest one: normally long there; if not, this picture goes unmeasured.
        GLint there = 0;
        glGetQueryObjectiv( m_query[m_at][1], GL_QUERY_RESULT_AVAILABLE, &there );
        if ( !there ) return;
        GLuint64 a = 0, b = 0;
        glGetQueryObjectui64v( m_query[m_at][0], GL_QUERY_RESULT, &a );
        glGetQueryObjectui64v( m_query[m_at][1], GL_QUERY_RESULT, &b );
        if ( b > a ) m_ms = (float)( (double)( b - a ) * 1e-6 );
        m_open[m_at] = false;
    }
    if ( !m_query[m_at][0] ) glGenQueries( 2, m_query[m_at] );
    rlDrawRenderBatchActive();
    glQueryCounter( m_query[m_at][0], GL_TIMESTAMP );
    m_begun = true;
}

void GpuTimer::end()
{
    if ( !m_begun ) return;
    rlDrawRenderBatchActive();
    glQueryCounter( m_query[m_at][1], GL_TIMESTAMP );
    m_open[m_at] = true;
    m_begun = false;
}

void GpuTimer::clear()
{
    for ( auto &q : m_query )
        if ( q[0] ) glDeleteQueries( 2, q );
    *this = GpuTimer();
}

void streamBuffer( unsigned &vbo, const void *data, size_t bytes )
{
    if ( !vbo ) glGenBuffers( 1, &vbo );
    glBindBuffer( GL_ARRAY_BUFFER, vbo );
    glBufferData( GL_ARRAY_BUFFER, (GLsizeiptr)bytes, data, GL_STREAM_DRAW );
    glBindBuffer( GL_ARRAY_BUFFER, 0 );
}

bool softwareCard()
{
    const char *who = (const char *)glGetString( GL_RENDERER );
    return who && ( strstr( who, "llvmpipe" ) || strstr( who, "softpipe" ) || strstr( who, "SwiftShader" ) );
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

SmoothTarget smoothTarget( int w, int h, int samples )
{
    SmoothTarget t;
    if ( samples < 2 || !glad_glRenderbufferStorageMultisample || !glad_glBlitFramebuffer ) return t;
    int most = 0;
    glGetIntegerv( GL_MAX_SAMPLES, &most );
    samples = std::min( samples, most );
    if ( samples < 2 ) return t;
    t.m_w = w;
    t.m_h = h;
    glGenFramebuffers( 1, &t.m_id );
    glBindFramebuffer( GL_FRAMEBUFFER, t.m_id );
    glGenRenderbuffers( 1, &t.m_color );
    glBindRenderbuffer( GL_RENDERBUFFER, t.m_color );
    glRenderbufferStorageMultisample( GL_RENDERBUFFER, samples, GL_RGBA16F, w, h );
    glFramebufferRenderbuffer( GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, t.m_color );
    glGenRenderbuffers( 1, &t.m_depth );
    glBindRenderbuffer( GL_RENDERBUFFER, t.m_depth );
    glRenderbufferStorageMultisample( GL_RENDERBUFFER, samples, GL_DEPTH_COMPONENT24, w, h );
    glFramebufferRenderbuffer( GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, t.m_depth );
    glBindRenderbuffer( GL_RENDERBUFFER, 0 );
    bool ok = glCheckFramebufferStatus( GL_FRAMEBUFFER ) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer( GL_FRAMEBUFFER, 0 );
    if ( !ok ) dropSmooth( t );   // the picture is drawn with a sample a pixel then
    return t;
}

void dropSmooth( SmoothTarget &t )
{
    if ( t.m_id ) glDeleteFramebuffers( 1, &t.m_id );
    if ( t.m_color ) glDeleteRenderbuffers( 1, &t.m_color );
    if ( t.m_depth ) glDeleteRenderbuffers( 1, &t.m_depth );
    t = SmoothTarget();
}

void smoothBegin( const SmoothTarget &t )
{
    if ( !t.m_id ) return;
    glBindFramebuffer( GL_FRAMEBUFFER, t.m_id );
    glEnable( GL_MULTISAMPLE );
}

void smoothEnd( const SmoothTarget &t, unsigned to )
{
    if ( !t.m_id ) return;
    rlDrawRenderBatchActive();
    glBindFramebuffer( GL_READ_FRAMEBUFFER, t.m_id );
    glBindFramebuffer( GL_DRAW_FRAMEBUFFER, to );
    glBlitFramebuffer( 0, 0, t.m_w, t.m_h, 0, 0, t.m_w, t.m_h, GL_COLOR_BUFFER_BIT, GL_NEAREST );
    glBindFramebuffer( GL_FRAMEBUFFER, to );
}

RenderTexture2D floatTarget( int w, int h ) { return plainTarget( w, h, PIXELFORMAT_UNCOMPRESSED_R16, TEXTURE_WRAP_REPEAT ); }

RenderTexture2D byteTarget( int w, int h ) { return plainTarget( w, h, PIXELFORMAT_UNCOMPRESSED_GRAYSCALE, TEXTURE_WRAP_CLAMP ); }

}   // namespace grave
