/**
 * @file Kits.cpp
 * @brief The visible upgrades (Kits.h), measured to the body: rays from above, from the side and from both ends say where
 *        the sheet metal is, so that a plate lies on a door whichever of the sixteen cars it is.
 * @author Rene Weller
 */
#include "Kits.h"
#include "Sim.h"
#include "Util.h"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <map>
#include <vector>

namespace grave
{

namespace
{

/** @brief A car's body to be measured. */
class Probe
{
public:
    explicit Probe( const std::string &model )
    {
        if ( const Forge::Glb *g = Forge::shell( model ) ) m_p = &g->m_pos;
    }

    /** @return whether there is a body */
    bool ok() const { return m_p && !m_p->empty(); }

    /**
     * @brief The outermost point of the body along an axis.
     * @param[in] axis  0 x, 1 y, 2 z
     * @param[in] sign  +1 the largest, -1 the smallest
     * @param[in] a     the place on the next axis (x: y, y: z, z: x)
     * @param[in] b     .. on the one after it (x: z, y: x, z: y)
     * @param[in] none  what to return when the ray hits nothing
     */
    float hit( int axis, float sign, float a, float b, float none ) const
    {
        if ( !ok() ) return none;
        const std::vector<float> &p = *m_p;
        const int u = ( axis + 1 ) % 3, v = ( axis + 2 ) % 3;
        float     best = -1e9f;
        for ( size_t t = 0; t + 8 < p.size(); t += 9 )
        {
            const float *A = &p[t], *B = A + 3, *C = A + 6;
            float d0 = ( B[u] - a ) * ( C[v] - b ) - ( C[u] - a ) * ( B[v] - b );
            float d1 = ( C[u] - a ) * ( A[v] - b ) - ( A[u] - a ) * ( C[v] - b );
            float d2 = ( A[u] - a ) * ( B[v] - b ) - ( B[u] - a ) * ( A[v] - b );
            if ( !( ( d0 >= 0 && d1 >= 0 && d2 >= 0 ) || ( d0 <= 0 && d1 <= 0 && d2 <= 0 ) ) ) continue;
            float s = d0 + d1 + d2;
            if ( std::fabs( s ) < 1e-9f ) continue;
            best = std::max( best, sign * ( d0 * A[axis] + d1 * B[axis] + d2 * C[axis] ) / s );
        }
        return best < -1e8f ? none : best * sign;
    }
    float top( float x, float z, float none = -1.0f ) const { return hit( 1, 1, z, x, none ); }
    float side( float y, float z, float none ) const { return hit( 0, 1, y, z, none ); }
    float nose( float x, float y, float none ) const { return hit( 2, -1, x, y, none ); }
    float tail( float x, float y, float none ) const { return hit( 2, 1, x, y, none ); }

private:
    const std::vector<float> *m_p = nullptr;
};

/** @brief Collects a model's lines. */
struct Maker
{
    ModelDef m;

    void add( const char *fmt, ... )
    {
        char    line[640];
        va_list a;
        va_start( a, fmt );
        vsnprintf( line, sizeof line, fmt, a );
        va_end( a );
        m.m_parts.push_back( parseLine( line ) );
    }
    /** @brief A round bolt's head, facing along x (side +1 or -1), y or z. */
    void bolt( float x, float y, float z, int axis, float sign )
    {
        const char *way = axis == 0 ? "roll=90" : axis == 2 ? "pitch=90" : "roll=0";
        (void)sign;
        add( "disc r=0.022 h=0.03 seg=6 %s x=%.3f y=%.3f z=%.3f color=#a4a8ac mat=metal", way, x, y, z );
    }
};

const char *const Steel[4] = { "#8d9499", "#a39c90", "#7f7a72", "#979ea3" };

}   // namespace

int kitPanel( KitE k )
{
    // (Renderer::panelBoxes: 0 the front bumper, 1 the rear one, 2 the bonnet, 3 the left door, 4 the right one, 5 the boot)
    switch ( k )
    {
    case KitE::FRONT: return 0;
    case KitE::BONNET: return 2;
    case KitE::LEFT: return 3;
    case KitE::RIGHT: return 4;
    case KitE::REAR: return 1;
    default: return -1;
    }
}

KitLook kitLook( const CarSetup &s )
{
    auto    stage = []( int lv ) { return std::clamp( ( lv + 1 ) / 2, 0, 3 ); };
    KitLook k;
    k.m_engine = stage( s.m_engine );
    k.m_tires = stage( s.m_tires );
    k.m_armor = std::min( 3, stage( s.m_armor ) + ( s.m_plating > 0 ? 1 : 0 ) );
    k.m_ram = s.m_ram;
    return k;
}

std::string kitName( const CarDef &d, const KitLook &k, KitE part )
{
    // (only what a group shows is in its name: a stage on the engine does not build the door plates anew)
    int e = 0, t = 0, a = 0;
    switch ( part )
    {
    case KitE::FIX: e = k.m_engine, t = k.m_tires, a = k.m_armor >= 3 ? 3 : 0; break;
    case KitE::BONNET: e = k.m_engine; break;
    case KitE::FRONT: a = k.m_ram ? 9 : k.m_armor; break;
    default: a = k.m_armor; break;
    }
    return "_kit_" + d.m_name + "_" + std::to_string( (int)part ) + "_" + std::to_string( e ) + std::to_string( t ) + std::to_string( a );
}

WheelSpot kitWheel( const WheelSpot &w, int lv )
{
    WheelSpot o = w;
    float     more = w.m_w * 0.075f * std::clamp( lv, 0, 6 );
    o.m_w += more;
    o.m_pos.x += ( w.m_pos.x < 0 ? -0.5f : 0.5f ) * more;
    return o;
}

ModelDef kitModel( const CarDef &d, const ModelMesh &mesh, const Vector4 &box, const KitLook &k, KitE part )
{
    Maker q;
    q.m.m_name = kitName( d, k, part );
    Probe body( d.m_model );
    if ( !body.ok() || mesh.m_wheels.empty() ) return q.m;
    const float W = box.x, roof = box.y, L = box.z;
    // The axles from the nose back (a pair on one corner counts once, the outer one).
    std::vector<WheelSpot> axles;
    for ( const WheelSpot &w : mesh.m_wheels )
    {
        if ( w.m_pos.x < 0 ) continue;
        bool known = false;
        for ( WheelSpot &a : axles )
            if ( std::fabs( a.m_pos.z - w.m_pos.z ) < 0.15f )
            {
                known = true;
                if ( w.m_pos.x > a.m_pos.x ) a = w;
            }
        if ( !known ) axles.push_back( w );
    }
    std::sort( axles.begin(), axles.end(), []( const WheelSpot &a, const WheelSpot &b ) { return a.m_pos.z < b.m_pos.z; } );
    const WheelSpot &front = axles.front(), &second = axles[std::min<size_t>( 1, axles.size() - 1 )], &last = axles.back();
    const float      fz = front.m_pos.z, fr = front.m_r;
    const float      d0 = fz + fr + 0.13f, d1 = second.m_pos.z - second.m_r - 0.11f;   // the sill between the wheels
    if ( d1 - d0 < 0.5f ) return q.m;
    switch ( part )
    {
    case KitE::FIX:
    {
        for ( float s : { -1.0f, 1.0f } )
        {
            // The pipes along the sills: one, then two, the exhausts turned out before the rear wheel.
            for ( int n = 0; n < std::min( k.m_engine, 2 ); ++n )
            {
                float y = 0.27f + 0.1f * n, a = d0 + 0.1f * n, b = d1 - 0.16f - 0.18f * n;
                float xa = body.side( y + 0.08f, a, W ) - 0.04f, xm = std::max( body.side( y + 0.05f, 0.5f * ( a + b ), W ), body.side( y + 0.05f, b, W ) ) + 0.045f;
                q.add( "tube pts=\"%.3f,%.3f,%.3f;%.3f,%.3f,%.3f;%.3f,%.3f,%.3f;%.3f,%.3f,%.3f;%.3f,%.3f,%.3f\" r=0.047 n=3 seg=8 color=#cfd3d8 mat=metal",
                       s * xa, y + 0.1f, a, s * xm, y + 0.02f, a + 0.16f, s * xm, y, 0.5f * ( a + b ), s * xm, y, b, s * ( xm + 0.1f ), y, b + 0.15f );
                q.add( "disc r=0.036 h=0.012 seg=8 rot=%.1f pitch=90 x=%.3f y=%.3f z=%.3f color=#0c0b0a", s > 0 ? -34.0f : 34.0f, s * ( xm + 0.104f ), y, b + 0.157f );
            }
            if ( k.m_engine >= 1 )
            {
                // a shield over them, drilled
                float a = d0 + 0.42f, b = d1 - 0.42f, y = 0.31f, x = body.side( y, 0.5f * ( a + b ), W ) + 0.1f;
                if ( b - a > 0.4f )
                {
                    q.add( "box w=0.014 h=%.3f d=%.3f round=0.006 x=%.3f y=%.3f z=%.3f color=#8f9499 mat=metal", k.m_engine >= 2 ? 0.17f : 0.1f, b - a, s * x, k.m_engine >= 2 ? 0.32f : 0.27f, 0.5f * ( a + b ) );
                    for ( float z = a + 0.1f; z < b - 0.05f; z += 0.13f ) q.add( "disc r=0.022 h=0.018 seg=6 roll=90 x=%.3f y=%.3f z=%.3f color=#15130f", s * x, k.m_engine >= 2 ? 0.32f : 0.27f, z );
                }
            }
            if ( k.m_engine >= 3 )
                // Four stubs out of each wing, straight from the cylinders.
                for ( int n = 0; n < 4; ++n )
                {
                    float z = d0 - 0.05f + 0.125f * n, y = std::min( 0.62f, roof * 0.46f ), x = body.side( y, z, W );
                    q.add( "tube pts=\"%.3f,%.3f,%.3f;%.3f,%.3f,%.3f;%.3f,%.3f,%.3f\" r=0.034 r2=0.04 n=3 seg=8 color=%s mat=metal", s * ( x - 0.06f ), y - 0.03f, z, s * ( x + 0.07f ), y, z + 0.02f, s * ( x + 0.15f ), y + 0.13f,
                           z + 0.1f, n % 2 ? "#c8b49a" : "#d2cfc8" );
                    q.add( "disc r=0.031 h=0.012 seg=8 roll=%.1f x=%.3f y=%.3f z=%.3f color=#0c0b0a", s * -28.0f, s * ( x + 0.153f ), y + 0.137f, z + 0.106f );
                }
            // Arches over the wider wheels.
            if ( k.m_tires >= 1 )
                for ( const WheelSpot &axle : axles )
                {
                    float z = axle.m_pos.z, r = axle.m_r, w = axle.m_w, wx = axle.m_pos.x + w * 0.5f + w * 0.075f * 2.0f * k.m_tires;
                    float R = r + 0.075f, in = body.side( r + R * 0.72f, z, W ) - 0.05f, out = std::max( wx + 0.015f, in + 0.09f );
                    std::string pts;
                    char        one[64];
                    for ( int a = 18; a <= 162; a += 18 )
                    {
                        snprintf( one, sizeof one, "%s%.3f,%.3f,%.3f", pts.empty() ? "" : ";", s * 0.5f * ( in + out ), r + R * std::sin( a * Deg ), z - R * std::cos( a * Deg ) );
                        pts += one;
                    }
                    q.add( "band pts=\"%s\" w=%.3f side=\"1,0,0\" n=3 color=#1c1c1e", pts.c_str(), out - in );
                    if ( k.m_tires >= 2 )
                    {
                        // a worked lip, and rivets where it sits on the wing
                        std::string lip;
                        for ( int a = 18; a <= 162; a += 18 )
                        {
                            snprintf( one, sizeof one, "%s%.3f,%.3f,%.3f", lip.empty() ? "" : ";", s * out, r + R * std::sin( a * Deg ), z - R * std::cos( a * Deg ) );
                            lip += one;
                        }
                        q.add( "tube pts=\"%s\" r=0.02 n=2 seg=6 color=%s", lip.c_str(), k.m_tires >= 3 ? "paint3" : "#2a2a2c" );
                        for ( int a = 36; a <= 144; a += 27 )
                            q.add( "disc r=0.016 h=0.016 seg=6 pitch=%.0f x=%.3f y=%.3f z=%.3f color=#9ea2a6 mat=metal", (float)( 90 - a ), s * ( in + 0.055f ), r + ( R + 0.012f ) * std::sin( a * Deg ), z - ( R + 0.012f ) * std::cos( a * Deg ) );
                    }
                }
        }
        if ( k.m_armor >= 3 )
        {
            // Two riveted straps over the roof: along its highest ridge as far as it stays level.
            const float x = W * 0.42f;
            float       y0 = 0.0f, mid = 0.0f;
            for ( float z = -0.3f * L; z < 0.75f * L; z += 0.1f )
                if ( float y = body.top( x, z ); y > y0 + 0.004f ) y0 = y, mid = z;
            float a = mid, b = mid;
            while ( a > -0.4f * L && body.top( x, a - 0.08f ) > y0 - 0.09f ) a -= 0.08f;
            while ( b < 0.85f * L && body.top( x, b + 0.08f ) > y0 - 0.09f ) b += 0.08f;
            if ( b - a > 0.5f )
                for ( float s : { -1.0f, 1.0f } )
                {
                    std::string pts;
                    const int   n = std::clamp( (int)( ( b - a ) / 0.22f ), 3, 12 );
                    float       tilt = 0.0f;
                    for ( int i = 0; i <= n; ++i )
                    {
                        // (over ribs and lamps the strap keeps its line)
                        float z = lerpf( a, b, i / (float)n ), y = std::max( body.top( x, z ), 0.5f * ( body.top( x - 0.1f, z ) + body.top( x + 0.1f, z ) ) );
                        y = std::min( y, y0 + 0.01f );
                        tilt += ( body.top( x + 0.1f, z, y ) - body.top( x - 0.1f, z, y ) ) / 0.2f / ( n + 1 );
                        char one[64];
                        snprintf( one, sizeof one, "%s%.3f,%.3f,%.3f", pts.empty() ? "" : ";", s * x, y + 0.02f, z );
                        pts += one;
                        if ( i > 0 && i < n )
                            for ( float o : { -0.1f, 0.1f } ) q.bolt( s * ( x + o ), y + 0.03f + clampf( tilt, -0.4f, 0.4f ) * o, z, 1, 1 );
                    }
                    q.add( "band pts=\"%s\" w=0.26 side=\"1,%.3f,0\" n=2 color=%s mat=metal noise=0.12", pts.c_str(), s * clampf( tilt, -0.4f, 0.4f ), s > 0 ? Steel[0] : Steel[3] );
                }
        }
        break;
    }
    case KitE::BONNET:
    {
        if ( k.m_engine < 2 ) break;
        const Vector3 gun = d.m_mountFront;
        const float   x = std::min( 0.46f, W * 0.52f ), z = gun.z - 0.02f, half = 0.29f;
        float         ya = body.top( x, z - half ), ym = body.top( x, z ), yb = body.top( x, z + half );
        bool          flat = box.w > -1e5f && ya > 0.3f && yb > 0.3f && std::fabs( ya - yb ) < 0.2f && std::fabs( ym - 0.5f * ( ya + yb ) ) < 0.06f && std::fabs( ym - gun.y ) < 0.3f;
        if ( flat )
        {
            // Scoops on both sides of the gun; the last stage: tall ones, polished, their flaps red.
            bool  tall = k.m_engine >= 3;
            float h = tall ? 0.24f : 0.115f, w = tall ? 0.27f : 0.25f, pitch = std::atan2( yb - ya, 2 * half ) / Deg;
            for ( float s : { -1.0f, 1.0f } )
            {
                q.add( "loft pts=\"%.3f,%.3f;%.3f,%.3f;%.3f,%.3f;%.3f,%.3f;%.3f,%.3f;%.3f,%.3f\" prof=\"0.018,%.3f;0,%.3f;0,%.3f;0.018,%.3f\" corner=0.02 rot=90 pitch=-90 roll=%.2f y=%.3f z=%.3f x=0 color=%s mat=%s", half,
                       -0.03f, -half + 0.05f, -0.03f, -half, h, -half * 0.5f, h * 1.06f, half * 0.35f, h * 0.8f, half, 0.015f, s * x - w * 0.5f, s * x - w * 0.5f + 0.018f, s * x + w * 0.5f - 0.018f, s * x + w * 0.5f, 0.0f, ym, z,
                       tall ? "#c6cacf" : "paint", tall ? "metal" : "paint" );
                q.add( "box w=%.3f h=%.3f d=0.02 round=0 x=%.3f y=%.3f z=%.3f color=#0a0a0b", w * 0.82f, h * 0.7f, s * x, ym + h * 0.16f, z - half + 0.012f );
                if ( tall )
                    for ( float o : { -0.075f, 0.0f, 0.075f } ) q.add( "disc r=0.036 h=0.012 seg=10 pitch=78 x=%.3f y=%.3f z=%.3f color=#c81c14 mat=paint", s * x + o, ym + h * 0.55f, z - half - 0.004f );
                (void)pitch;
            }
        }
        else
        {
            // No bonnet to put anything on: chrome stacks up both sides behind the cab.
            float back = clampf( fz + fr + 0.75f, -0.2f * L, 0.45f * L );
            for ( float s : { -1.0f, 1.0f } )
                for ( int n = 0; n < ( k.m_engine >= 3 ? 2 : 1 ); ++n )
                {
                    float zz = back + 0.17f * n, x0 = 0.0f, up = body.top( W * 0.8f, zz, roof );
                    for ( float y = 0.5f; y < up; y += 0.15f ) x0 = std::max( x0, body.side( y, zz, 0.0f ) );
                    x0 = std::max( x0, W * 0.7f ) + 0.075f;
                    float high = std::max( up, roof * 0.9f ) + 0.28f + 0.1f * n;
                    q.add( "tube pts=\"%.3f,0.35,%.3f;%.3f,0.5,%.3f;%.3f,%.3f,%.3f;%.3f,%.3f,%.3f\" r=0.062 n=3 seg=10 color=#cdd1d6 mat=metal", s * ( x0 - 0.1f ), zz - 0.1f, s * x0, zz, s * x0, high - 0.1f, zz, s * ( x0 + 0.02f ),
                           high, zz + 0.06f );
                    q.add( "disc r=0.05 h=0.012 seg=10 x=%.3f y=%.3f z=%.3f color=#0c0b0a", s * ( x0 + 0.021f ), high + 0.004f, zz + 0.062f );
                    for ( float y : { 0.75f, 0.75f + 0.5f * ( high - 1.0f ) } ) q.add( "ring r=0.066 thick=0.014 seg=12 x=%.3f y=%.3f z=%.3f color=#3a3a3c", s * x0, y, zz );
                }
        }
        break;
    }
    case KitE::LEFT:
    case KitE::RIGHT:
    {
        if ( k.m_armor < 1 ) break;
        const float s = part == KitE::LEFT ? -1.0f : 1.0f;
        const int   n = d1 - d0 > 1.5f ? 3 : 2;
        const float y0 = k.m_engine >= 1 ? 0.45f : 0.36f, y1 = std::min( roof * 0.62f, 0.86f ), each = ( d1 - d0 ) / n;
        for ( int i = 0; i < n; ++i )
        {
            // Each plate leans as the door does.
            float a = d0 + each * i + 0.02f, b = d0 + each * ( i + 1 ) - 0.02f, z = 0.5f * ( a + b ), h = y1 - y0 - ( i % 2 ? 0.05f : 0.0f );
            float lo = body.side( y0 + 0.05f, z, W ), hi = body.side( y0 + h - 0.05f, z, W ), xa = body.side( y0 + 0.5f * h, a + 0.03f, W ), xb = body.side( y0 + 0.5f * h, b - 0.03f, W ), xm = body.side( y0 + 0.5f * h, z, W );
            float roll = std::atan2( lo - hi, h - 0.1f ) / Deg, rot = std::atan2( xb - xa, b - a - 0.06f ) / Deg;
            roll = clampf( roll, -25, 25 ), rot = clampf( rot, -12, 12 );
            float x = std::max( { xm, 0.5f * ( lo + hi ), 0.5f * ( xa + xb ) } ) + 0.022f;
            q.add( "box w=0.034 h=%.3f d=%.3f round=0.007 roll=%.2f rot=%.2f x=%.3f y=%.3f z=%.3f color=%s mat=metal noise=0.14", h, b - a, s * roll, s * -rot, s * x, y0 + 0.5f * h, z, Steel[( i + ( s > 0 ? 1 : 0 ) ) % 4] );
            for ( float yy : { -0.4f, 0.4f } )
                for ( float zz : { -0.42f, 0.42f } )
                    q.bolt( s * ( x + 0.018f - std::tan( roll * Deg ) * yy * h + std::tan( rot * Deg ) * zz * ( b - a ) ), y0 + 0.5f * h + yy * h, z + zz * ( b - a ), 0, s );
        }
        if ( k.m_armor >= 2 && roof < 1.75f )   // (a van has no windows there)
        {
            // Slats over the side windows.
            const float up = std::min( roof - 0.12f, 1.22f );
            for ( int i = 0; i < 3; ++i )
            {
                float y = lerpf( y1 + 0.09f, up, i / 2.0f ), a = d0 + 0.12f + 0.1f * i, b = d1 - 0.05f - 0.08f * i;
                if ( y > roof - 0.06f || b - a < 0.4f ) continue;
                float xa = body.side( y, a, 0.0f ), xm = body.side( y, 0.5f * ( a + b ), 0.0f ), xb = body.side( y, b, 0.0f );
                if ( std::min( { xa, xm, xb } ) < 0.3f ) continue;
                q.add( "band pts=\"%.3f,%.3f,%.3f;%.3f,%.3f,%.3f;%.3f,%.3f,%.3f\" w=0.055 side=\"%.2f,1,0\" n=3 color=%s mat=metal", s * ( xa + 0.03f ), y, a, s * ( xm + 0.035f ), y, 0.5f * ( a + b ), s * ( xb + 0.03f ), y, b, s * -0.45f, Steel[i] );
            }
        }
        if ( k.m_armor >= 3 )
        {
            // A skirt over the rear wheel.
            const float rz = last.m_pos.z, rr = last.m_r;
            float       x = last.m_pos.x + last.m_w * ( 0.5f + 0.075f * 2.0f * k.m_tires ) + 0.05f;
            x = std::max( x, body.side( rr + 0.3f, rz, W ) + 0.03f );
            q.add( "loft pts=\"%.3f,%.3f;%.3f,%.3f;%.3f,%.3f;%.3f,%.3f\" prof=\"0,0;0,0.03\" rot=90 pitch=-90 x=%.3f color=%s mat=metal noise=0.14", rz - rr - 0.12f, rr + 0.02f, rz + rr + 0.12f, rr + 0.02f, rz + rr * 0.75f, rr * 2.0f + 0.13f,
                   rz - rr * 0.75f, rr * 2.0f + 0.13f, s > 0 ? x : -x - 0.03f, Steel[2] );
            for ( float o : { -0.8f, -0.27f, 0.27f, 0.8f } ) q.bolt( s * ( x + 0.032f ), rr + 0.09f, rz + o * rr, 0, s );
        }
        break;
    }
    case KitE::REAR:
    {
        if ( k.m_armor < 2 ) break;
        // Two plates across the tail, under the lamps, a bar over them.
        for ( float s : { -1.0f, 1.0f } )
        {
            float x = s * W * 0.42f, y = 0.5f, z = std::max( body.tail( x, y, L ), body.tail( x, y + 0.1f, L ) ) + 0.024f;
            q.add( "box w=%.3f h=0.26 d=0.034 round=0.007 x=%.3f y=%.3f z=%.3f color=%s mat=metal noise=0.14", W * 0.78f, x, y, z, Steel[s > 0 ? 0 : 2] );
            for ( float o : { -0.33f, 0.33f } )
                for ( float yy : { -0.09f, 0.09f } ) q.bolt( x + o * W, y + yy, z + 0.02f, 2, 1 );
        }
        break;
    }
    case KitE::FRONT:
    {
        if ( d.m_name == "shovelhead" ) break;   // it has a plough of its own
        const float y = 0.5f, z = std::min( { body.nose( 0, y, -L ), body.nose( W * 0.5f, y, -L ), body.nose( 0, 0.36f, -L ) } );
        if ( k.m_ram )
        {
            // The plough: two plates meeting before the bumper, striped, held by four struts.
            const float w = W * 0.98f, tip = z - 0.52f, back = z - 0.1f;
            q.add( "loft pts=\"0,%.3f;%.3f,%.3f;%.3f,%.3f;0,%.3f;%.3f,%.3f;%.3f,%.3f\" prof=\"0.02,0.15;0,0.17;0,0.6;0.02,0.62\" color=#5d6266 mat=metal noise=0.14", tip, w, back, w, back + 0.06f, tip + 0.075f, -w, back + 0.06f, -w, back );
            float slope = std::atan2( back - tip, w ) / Deg, leg = std::sqrt( w * w + ( back - tip ) * ( back - tip ) );
            for ( float s : { -1.0f, 1.0f } )
            {
                for ( int n = 0; n < 4; ++n )
                {
                    float u = ( n + 0.5f ) / 4.0f;
                    q.add( "box w=%.3f h=0.4 d=0.012 round=0 rot=%.2f x=%.3f y=0.39 z=%.3f color=%s mat=paint", leg / 8.0f, s * -slope * -1.0f, s * w * u, lerpf( tip, back, u ) - 0.008f, "#e0b010" );
                }
                q.add( "tube pts=\"%.3f,0.3,%.3f;%.3f,0.42,%.3f\" r=0.035 color=#3c3e42 mat=metal", s * w * 0.6f, lerpf( tip, back, 0.6f ) + 0.05f, s * w * 0.55f, z + 0.12f );
                q.add( "tube pts=\"%.3f,0.5,%.3f;%.3f,0.5,%.3f\" r=0.035 color=#3c3e42 mat=metal", s * w * 0.2f, lerpf( tip, back, 0.2f ) + 0.05f, s * w * 0.3f, z + 0.12f );
            }
            q.add( "tube pts=\"0,0.13,%.3f;0,0.64,%.3f\" r=0.04 seg=8 color=#83888c mat=metal", tip, tip );
        }
        else if ( k.m_armor >= 2 )
        {
            // A bull bar; the last stage puts a plate behind it and points on it.
            const float zz = z - 0.13f, w = W * 0.72f;
            q.add( "tube pts=\"%.3f,0.27,%.3f;%.3f,0.34,%.3f;%.3f,0.66,%.3f;%.3f,0.76,%.3f;%.3f,0.76,%.3f;%.3f,0.66,%.3f;%.3f,0.34,%.3f;%.3f,0.27,%.3f\" r=0.036 n=3 seg=8 color=#33363a mat=metal", -w, zz + 0.2f, -w, zz, -w, zz, -w * 0.8f, zz,
                   w * 0.8f, zz, w, zz, w, zz, w, zz + 0.2f );
            q.add( "tube pts=\"%.3f,0.48,%.3f;%.3f,0.48,%.3f\" r=0.03 seg=8 color=#33363a mat=metal", -w, zz, w, zz );
            for ( float s : { -1.0f, 1.0f } ) q.add( "tube pts=\"%.3f,0.3,%.3f;%.3f,0.76,%.3f\" r=0.03 seg=8 color=#33363a mat=metal", s * w * 0.4f, zz + 0.02f, s * w * 0.4f, zz );
            if ( k.m_armor >= 3 )
            {
                q.add( "box w=%.3f h=0.2 d=0.03 round=0.007 y=0.4 z=%.3f color=%s mat=metal noise=0.14", w * 1.7f, zz + 0.03f, Steel[1] );
                for ( float s : { -0.85f, -0.4f, 0.4f, 0.85f } ) q.add( "spike r=0.045 len=0.2 seg=8 x=%.3f y=0.6 z=%.3f color=#9ba0a5 mat=metal", s * w, zz - 0.02f );
            }
        }
        break;
    }
    default: break;
    }
    return q.m;
}

}   // namespace grave
