/**
 * @file CrowdBake.cpp
 * @brief Makes assets/models/people3d/crowd.bin (GravePrix --bake-crowd OUT LOOKS LIBRARY, docs/DESIGN.md "The
 *        crowd"): the race-goers' bodies (tools/make_people_mpfb.py, "crowd_...") cut down to three levels of detail,
 *        and every clip of theirs as bone matrices. The clips stand and sit as the CC0 animation library does; the
 *        clapping, cheering, filming, flags and banners are arms set by IK on top (as People.cpp's).
 * @author Rene Weller
 */
#include "Crowd.h"

#include "People.h"
#include "Simplify.h"
#include "Tools.h"

#include <raymath.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace grave
{

namespace
{

constexpr float Rate = 12.0f;   ///< baked frames a second (the shader blends between them)

/** @brief The rig's bones the crowd keeps; the fingers go with the hands, the toes with the feet. */
const char *BoneNames[20] = { "pelvis",     "spine_01",   "spine_02",   "spine_03",   "neck_01", "Head",    "clavicle_l",
                              "clavicle_r", "upperarm_l", "upperarm_r", "lowerarm_l", "lowerarm_r", "hand_l", "hand_r",
                              "thigh_l",    "thigh_r",    "calf_l",     "calf_r",     "foot_l",  "foot_r" };

/** @return a frame: x to the figure's right, y up, z back, at a point */
Matrix frame( Vector3 at, Vector3 x, Vector3 y, float sx = 1.0f, float sy = 1.0f, float sz = 1.0f )
{
    y = Vector3Normalize( y );
    x = Vector3Normalize( Vector3Subtract( x, Vector3Scale( y, Vector3DotProduct( x, y ) ) ) );
    Vector3 z = Vector3CrossProduct( x, y );
    Matrix  m = MatrixIdentity();
    m.m0 = x.x * sx, m.m1 = x.y * sx, m.m2 = x.z * sx;
    m.m4 = y.x * sy, m.m5 = y.y * sy, m.m6 = y.z * sy;
    m.m8 = z.x * sz, m.m9 = z.y * sz, m.m10 = z.z * sz;
    m.m12 = at.x, m.m13 = at.y, m.m14 = at.z;
    return m;
}

/** @return a half float */
unsigned short half( float f )
{
    unsigned u;
    memcpy( &u, &f, 4 );
    unsigned sign = ( u >> 16 ) & 0x8000u;
    int      e = (int)( ( u >> 23 ) & 0xffu ) - 112;
    unsigned m = u & 0x7fffffu;
    if ( e <= 0 ) return (unsigned short)sign;   // smaller than 6e-5: nothing
    if ( e >= 31 ) return (unsigned short)( sign | 0x7bffu );
    unsigned r = sign | ( (unsigned)e << 10 ) | ( m >> 13 );
    return (unsigned short)( r + ( ( m >> 12 ) & 1u ) );
}

float ease( float t )
{
    t = clampf( t, 0.0f, 1.0f );
    return t * t * ( 3.0f - 2.0f * t );
}

}   // namespace

/** @brief Poses one body for every clip. */
struct CrowdBaker
{
    People        m_p;
    People::Body  m_b;
    int           m_sit = -1, m_sitTalk = -1, m_phone = -1;
    float         m_k = 1.0f;        ///< its size against a body with shoulders at 1.455 m
    float         m_top = 1.75f, m_headZ = 0.0f;   ///< the skull
    float         m_shoulder = 1.45f;
    float         m_idle = 2.5f;     ///< the standing clip's length: the beat's loops divide it
    int           m_bone[20] = {};
    int           m_to[256] = {};    ///< a rig bone's crowd bone

    bool load( const std::string &look, const std::string &people, const std::string &library )
    {
        if ( !m_p.loadBody( m_b, look, people ) ) return false;
        SkinModel &sk = m_b.m_skin;
        sk.addClips( library + "/anim_library.glb", { "Sitting_Idle_Loop", "Sitting_Talking_Loop" } );
        sk.addClips( library + "/anim_library2.glb", { "Idle_TalkingPhone_Loop" } );
        m_sit = sk.clip( "Sitting_Idle_Loop" );
        m_sitTalk = sk.clip( "Sitting_Talking_Loop" );
        m_phone = sk.clip( "Idle_TalkingPhone_Loop" );
        if ( m_sit < 0 || m_sitTalk < 0 || m_phone < 0 ) return false;
        m_idle = sk.length( m_b.m_idle );
        for ( int i = 0; i < 20; ++i )
            if ( ( m_bone[i] = sk.bone( BoneNames[i] ) ) < 0 ) return false;
        for ( int i = 0; i < sk.bones() && i < 256; ++i )
        {
            int at = i;
            m_to[i] = 0;
            for ( ; at >= 0; at = sk.parent( at ) )
            {
                int k = 0;
                while ( k < 20 && m_bone[k] != at ) ++k;
                if ( k == 20 ) continue;
                m_to[i] = k;
                break;
            }
        }
        // The shoulders (the pose stands in the T-pose the clips are measured from) and the skull under the hair.
        m_shoulder = sk.ref( m_b.m_upperR ).translation.y;
        m_k = m_shoulder / 1.455f;
        // MakeHuman's heads are all but the same size, only the hair hides how far the skull reaches: from its joint.
        Vector3 joint = sk.ref( m_b.m_head ).translation;
        m_top = joint.y + 0.148f;
        m_headZ = joint.z + 0.005f;
        printf( "  shoulders %.2f, skull %.2f\n", m_shoulder, m_top );
        return true;
    }

    /** @brief The hips on a bench behind the feet, the feet flat on the floor before it. */
    void seat( std::vector<Transform> &pose ) const
    {
        const SkinModel &sk = m_b.m_skin;
        Vector3 want = { 0.0f, CrowdSeat + 0.10f * m_k, -0.34f }, at = pose[m_bone[0]].translation;
        Vector3 by = Vector3Subtract( want, at );
        for ( Transform &t : pose ) t.translation = Vector3Add( t.translation, by );
        for ( int k = 0; k < 2; ++k )
        {
            float   side = pose[m_b.m_thigh[k]].translation.x > pose[m_b.m_thigh[1 - k]].translation.x ? 1.0f : -1.0f;
            float   ankle = sk.ref( m_b.m_foot[k] ).translation.y;
            Vector3 foot = { side * 0.12f * m_k, ankle, 0.03f + side * 0.03f };
            sk.reach( pose, m_b.m_thigh[k], m_b.m_calf[k], m_b.m_foot[k], foot, { side * 0.25f, 0.6f, 1.0f } );
            int f = m_b.m_foot[k];
            sk.turn( pose, f, QuaternionMultiply( sk.ref( f ).rotation, QuaternionInvert( pose[f].rotation ) ), pose[f].translation );
        }
    }

    void pose( CrowdClip c, float t, std::vector<Transform> &pose, Matrix carry[4] ) const
    {
        const SkinModel &sk = m_b.m_skin;
        const People::Body &b = m_b;
        const float tau = 2.0f * PI, k = m_k;
        bool  sits = c >= CrowdClip::SIT && c <= CrowdClip::SIT_HOLD;
        int   base = c == CrowdClip::CHAT ? b.m_talk
                     : c == CrowdClip::FOLD ? b.m_idle2
                     : c == CrowdClip::CALL ? m_phone
                     : c == CrowdClip::SIT_CHAT ? m_sitTalk
                     : sits ? m_sit
                            : b.m_idle;
        sk.sample( base, t, pose );
        if ( sits )
            seat( pose );
        else
        {
            m_p.stand( b, pose );
            // Over the middle of its place (the clips stand where they were recorded).
            Vector3 hip = pose[m_bone[0]].translation;
            for ( Transform &tr : pose ) tr.translation.x -= hip.x, tr.translation.z -= hip.z;
        }
        float outR = pose[b.m_upperR].translation.x > pose[b.m_upperL].translation.x ? 1.0f : -1.0f, outL = -outR;
        auto  armR = [&]( Vector3 to, Vector3 bend ) { sk.reach( pose, b.m_upperR, b.m_lowerR, b.m_handR, to, bend ); };
        auto  armL = [&]( Vector3 to, Vector3 bend ) { sk.reach( pose, b.m_upperL, b.m_lowerL, b.m_handL, to, bend ); };
        auto  shrug = [&]( float lift ) {
            for ( int s = 0; s < 2; ++s )
            {
                int   cl = m_bone[6 + s];
                float o = s == 0 ? outL : outR;
                sk.turn( pose, cl, QuaternionFromAxisAngle( { 0, 0, 1 }, o * 20.0f * DEG2RAD * lift ), pose[cl].translation );
            }
        };
        auto lean = [&]( int bone, float deg ) {
            sk.turn( pose, bone, QuaternionFromAxisAngle( { 1, 0, 0 }, deg * DEG2RAD ), pose[bone].translation );
        };
        auto hop = [&]( float up ) {
            Vector3 feet[2] = { pose[b.m_foot[0]].translation, pose[b.m_foot[1]].translation };
            for ( Transform &tr : pose ) tr.translation.y += up;
            if ( up < 0 )
                for ( int s = 0; s < 2; ++s ) sk.reach( pose, b.m_thigh[s], b.m_calf[s], b.m_foot[s], feet[s], { 0, 0, 1 } );
        };
        Vector3 fore = { 0, 0, 0 };   // which way a held pole goes (zero: along the forearm)
        bool    eyes = false, banner = false;
        if ( c == CrowdClip::STAND || c == CrowdClip::HOLD || c == CrowdClip::WAVE || c == CrowdClip::FIST || c == CrowdClip::POINT )
            m_p.relaxArm( b, pose, false );
        if ( c == CrowdClip::STAND ) m_p.relaxArm( b, pose, true );
        auto chest = [&]() { return Vector3{ pose[m_bone[3]].translation.x, ( pose[b.m_upperR].translation.y + pose[b.m_upperL].translation.y ) * 0.5f - 0.15f * k,
                                             pose[m_bone[3]].translation.z }; };
        switch ( c )
        {
        case CrowdClip::SIT_LEAN:
        {
            // Elbows on the knees, the hands together before them.
            lean( m_bone[1], 26.0f );
            lean( m_bone[4], -14.0f );
            Vector3 knee = Vector3Lerp( pose[b.m_calf[0]].translation, pose[b.m_calf[1]].translation, 0.5f );
            for ( int s = 0; s < 2; ++s )
            {
                float   o = s == 0 ? outL : outR;
                Vector3 to = { knee.x + o * 0.045f, knee.y + 0.10f * k, knee.z + 0.10f };
                s == 0 ? armL( to, { o, -0.6f, 0.0f } ) : armR( to, { o, -0.6f, 0.0f } );
            }
            break;
        }
        case CrowdClip::CLAP:
        case CrowdClip::SIT_CLAP:
        {
            float beat = t / ( m_idle / std::round( m_idle / 0.42f ) );
            float open = 0.5f + 0.5f * std::cos( beat * tau );
            for ( int s = 0; s < 2; ++s )
            {
                float   o = s == 0 ? outL : outR;
                Vector3 to = Vector3Add( chest(), { o * ( 0.03f + 0.15f * open ), 0.03f - 0.03f * open, 0.32f * k } );
                s == 0 ? armL( to, { o, -0.7f, -0.3f } ) : armR( to, { o, -0.7f, -0.3f } );
            }
            break;
        }
        case CrowdClip::CHEER:
        case CrowdClip::JUMP:
        case CrowdClip::OLA:
        {
            float beat = t / ( m_idle / std::round( m_idle / 0.6f ) ), lift = 1.0f, wave = 1.0f;
            if ( c == CrowdClip::OLA )
            {
                lift = ease( t / 0.4f ) * ( 1.0f - ease( ( t - 0.7f ) / 0.7f ) );
                wave = 0.0f;
                hop( 0.05f * lift );
            }
            if ( c == CrowdClip::JUMP )
            {
                float s = std::sin( beat * tau );
                hop( ( s > 0 ? 0.18f : 0.07f ) * s * k );
            }
            else if ( c == CrowdClip::CHEER )
                hop( 0.025f * k * std::sin( beat * tau ) );
            shrug( lift );
            for ( int s = 0; s < 2; ++s )
            {
                float   o = s == 0 ? outL : outR, w = beat * tau + s * 1.3f;
                Vector3 sh = pose[s == 0 ? b.m_upperL : b.m_upperR].translation, hand = pose[s == 0 ? b.m_handL : b.m_handR].translation;
                Vector3 up = Vector3Add( sh, { o * ( 0.16f + 0.12f * std::sin( w ) * wave ), 0.50f * k, 0.08f + 0.05f * std::cos( w ) * wave } );
                Vector3 to = Vector3Lerp( hand, up, lift );
                s == 0 ? armL( to, { o, -0.4f, -0.4f } ) : armR( to, { o, -0.4f, -0.4f } );
            }
            break;
        }
        case CrowdClip::WAVE:
        {
            float w = t / ( m_idle / std::round( m_idle / 0.7f ) ) * tau;
            shrug( 0.5f );
            armR( Vector3Add( pose[b.m_upperR].translation, { outR * ( 0.16f + 0.17f * std::sin( w ) ), 0.50f * k, 0.08f } ), { outR, -0.4f, -0.4f } );
            break;
        }
        case CrowdClip::FIST:
        {
            float w = t / ( m_idle / std::round( m_idle / 0.55f ) ) * tau, up = 0.5f + 0.5f * std::sin( w );
            hop( 0.02f * k * std::sin( w ) );
            armR( Vector3Add( pose[b.m_upperR].translation, { outR * 0.12f, ( 0.22f + 0.30f * up ) * k, 0.20f - 0.08f * up } ), { outR, -0.5f, -0.2f } );
            armL( Vector3Add( pose[b.m_upperL].translation, { outL * 0.10f, -0.20f * k, 0.26f } ), { outL, -0.8f, -0.3f } );
            break;
        }
        case CrowdClip::POINT:
        {
            float w = std::sin( t / m_idle * tau );
            armR( Vector3Add( pose[b.m_upperR].translation, { outR * ( 0.05f + 0.22f * w ), 0.02f, 0.52f * k } ), { outR, -1.0f, -0.2f } );
            break;
        }
        case CrowdClip::FILM:
        case CrowdClip::SIT_FILM:
        case CrowdClip::BINO:
        {
            float   pan = 0.05f * std::sin( t / m_idle * tau ), near = c == CrowdClip::BINO ? 0.13f : 0.27f * k;
            Vector3 head = pose[b.m_head].translation, at = Vector3Add( head, { pan, 0.09f * k, near + 0.05f } );
            armR( Vector3Add( at, { outR * 0.065f, -0.03f, -0.03f } ), { outR, -0.8f, 0.0f } );
            armL( Vector3Add( at, { outL * 0.065f, -0.03f, -0.03f } ), { outL, -0.8f, 0.0f } );
            eyes = true;
            break;
        }
        case CrowdClip::HOLD:
        case CrowdClip::SIT_HOLD:
        {
            float s = std::sin( t / m_idle * tau );
            armR( Vector3Add( pose[b.m_upperR].translation, { outL * 0.03f, -0.22f * k, 0.27f * k } ), { outR, -1.0f, 0.0f } );
            fore = { 0.05f * s, 1.0f, 0.10f };
            break;
        }
        case CrowdClip::FLAG:
        {
            float s = std::sin( t / ( m_idle / std::round( m_idle / 1.3f ) ) * tau );
            shrug( 0.6f );
            armR( Vector3Add( pose[b.m_upperR].translation, { outR * 0.05f + 0.12f * s, 0.48f * k, 0.12f } ), { outR, -0.3f, -0.6f } );
            armL( Vector3Add( pose[b.m_upperL].translation, { outL * 0.16f, 0.44f * k, 0.10f } ), { outL, -0.3f, -0.5f } );
            fore = { 0.95f * s, 1.0f, 0.15f };
            break;
        }
        case CrowdClip::BANNER:
        case CrowdClip::BANNER_UP:
        {
            float   s = std::sin( t / ( m_idle / std::round( m_idle / 1.3f ) ) * tau );
            Vector3 mid = chest();
            bool    up = c == CrowdClip::BANNER_UP;
            if ( up ) shrug( 0.8f );
            for ( int h = 0; h < 2; ++h )
            {
                float   o = h == 0 ? outL : outR;
                Vector3 to = up ? Vector3{ mid.x + o * 0.38f * k + 0.10f * s, mid.y + 0.62f * k + o * 0.05f * s, mid.z + 0.12f }
                                : Vector3{ mid.x + o * 0.36f * k, mid.y - 0.02f * k + 0.015f * s, mid.z + 0.32f * k };
                h == 0 ? armL( to, { o, -0.6f, -0.3f } ) : armR( to, { o, -0.6f, -0.3f } );
            }
            banner = true;
            break;
        }
        case CrowdClip::MOURN:
        {
            // The hands one over the other before the belt, the head bowed.
            Vector3 hip = pose[m_bone[0]].translation;
            armR( { hip.x + outR * 0.02f, hip.y - 0.02f, hip.z + 0.20f * k }, { outR, -0.2f, -0.5f } );
            armL( { hip.x + outL * 0.03f, hip.y + 0.02f, hip.z + 0.22f * k }, { outL, -0.2f, -0.5f } );
            lean( m_bone[4], 12.0f );
            lean( b.m_head, 14.0f + 2.0f * std::sin( t / m_idle * tau ) );
            break;
        }
        default: break;
        }
        // Where hats and held things go (all of them face -z in their own space, the figure +z here).
        std::vector<Matrix> mats;
        sk.skin( pose, mats );
        const Vector3 right = { outR, 0, 0 }, up = { 0, 1, 0 };
        carry[0] = MatrixMultiply( frame( { 0, m_top, m_headZ }, right, up ), mats[b.m_head] );
        Vector3 hand = pose[b.m_handR].translation, arm = Vector3Normalize( Vector3Subtract( hand, pose[b.m_lowerR].translation ) );
        Vector3 fist = Vector3Add( hand, Vector3Scale( arm, 0.075f * k ) );
        carry[1] = frame( fist, right, Vector3Length( fore ) > 0 ? fore : arm );
        carry[2] = frame( fist, right, up );
        if ( std::fabs( Vector3Normalize( Vector3Length( fore ) > 0 ? fore : arm ).x ) > 0.96f )
            carry[1] = frame( fist, { 0, -1, 0 }, arm );   // an arm straight out to the side
        if ( eyes )
        {
            Vector3 other = Vector3Add( pose[b.m_handL].translation, Vector3Scale( Vector3Normalize( Vector3Subtract( pose[b.m_handL].translation, pose[b.m_lowerL].translation ) ), 0.075f * k ) );
            carry[2] = frame( Vector3Lerp( fist, other, 0.5f ), right, up );
        }
        if ( banner )
        {
            Vector3 l = pose[b.m_handL].translation, r = pose[b.m_handR].translation;
            carry[1] = frame( Vector3Lerp( l, r, 0.5f ), Vector3Subtract( r, l ), up, Vector3Distance( l, r ) + 0.10f );
            carry[1].m14 += 0.03f;
        }
        carry[3] = MatrixMultiply( frame( sk.ref( m_bone[4] ).translation, right, up, k, k, k ), mats[m_bone[3]] );
    }

    /// How far a point lies below the hem of what is worn over it (0 at the hem).
    static float hemDrop( const std::vector<Vector3> &pos, const CrowdBodyFile &out, int cover, Vector3 p )
    {
        float drop = 1.0f;
        for ( size_t j = 0; j < pos.size(); ++j )
            if ( out.m_v[j].m_col[3] == cover && pos[j].y >= p.y && std::hypot( pos[j].x - p.x, pos[j].z - p.z ) < 0.15f )
                drop = std::min( drop, pos[j].y - p.y );
        return drop;
    }

    void mesh( CrowdBodyFile &out ) const
    {
        const People::Body &b = m_b;
        size_t n = b.m_role.size();
        out.m_top = m_top;
        out.m_headZ = m_headZ;
        out.m_shoulder = m_shoulder;
        // Each tinted role's mean colour: the vertices keep how they differ from it (folds, lips, brows), a shirt's
        // print half of it.
        double sum[6][4] = {};
        for ( size_t i = 0; i < n; ++i )
        {
            int r = b.m_role[i] == 5 ? 2 : b.m_role[i];
            for ( int c = 0; c < 3; ++c ) sum[r][c] += b.m_col[i * 4 + c];
            sum[r][3] += 1;
        }
        static const unsigned char role[6] = { CROWD_KEEP, CROWD_TOP, CROWD_LEGS, CROWD_HAIR, CROWD_SKIN, CROWD_LEGS };
        std::vector<Vector3>               pos( n );
        std::vector<std::array<float, 20>> weight( n );
        out.m_v.resize( n );
        for ( size_t i = 0; i < n; ++i )
        {
            CrowdVertex &v = out.m_v[i];
            pos[i] = { b.m_pos[i * 3], b.m_pos[i * 3 + 1], b.m_pos[i * 3 + 2] };
            for ( int c = 0; c < 3; ++c )
            {
                v.m_pos[c] = b.m_pos[i * 3 + c];
                v.m_nrm[c] = (signed char)std::lround( clampf( b.m_nrm[i * 3 + c], -1, 1 ) * 127 );
            }
            v.m_nrm[3] = 0;
            int r = b.m_role[i] == 5 ? 2 : b.m_role[i];
            double *s = sum[r], mean = ( s[0] * 0.3 + s[1] * 0.59 + s[2] * 0.11 ) / std::max( 1.0, s[3] );
            float   l = ( 0.3f * b.m_col[i * 4] + 0.59f * b.m_col[i * 4 + 1] + 0.11f * b.m_col[i * 4 + 2] ) / (float)std::max( 8.0, mean );
            for ( int c = 0; c < 3; ++c )
            {
                float q = b.m_col[i * 4 + c];
                if ( r == 1 ) q = 170.0f * clampf( 1.0f + ( l - 1.0f ) * 0.4f, 0.6f, 1.4f );
                if ( r == 2 || r == 3 ) q = 170.0f * clampf( l, 0.5f, 1.45f );
                if ( r == 4 ) q = 170.0f * clampf( (float)( b.m_col[i * 4 + c] * s[3] / std::max( 1.0, s[c] ) ), 0.3f, 1.45f );
                v.m_col[c] = (unsigned char)clampf( q, 0, 255 );
            }
            v.m_col[3] = role[r];
            // The weights on the crowd's bones, a hand's fingers added up.
            std::array<float, 20> &w = weight[i];
            w.fill( 0.0f );
            for ( int j = 0; j < 4; ++j ) w[m_to[b.m_ids[i * 4 + j]]] += b.m_wts[i * 4 + j];
            if ( role[r] == CROWD_TOP )
                for ( int j = 14; j < 16; ++j )   // a shirt's hem hangs from the hips, not from the thighs
                {
                    w[0] += w[j] * 0.75f;
                    w[j] *= 0.25f;
                }
        }
        // What lies under the shirt (waistband, shoulders) and in the trouser legs (socks) goes in and moves with the
        // cloth over it, so that it never shows through whatever the pose; just past the hem it goes over to its own.
        const std::vector<std::array<float, 20>> cloth = weight;
        for ( size_t i = 0; i < n; ++i )
        {
            const int what = out.m_v[i].m_col[3], cover = what == CROWD_KEEP ? CROWD_LEGS : CROWD_TOP;
            if ( what != CROWD_LEGS && what != CROWD_SKIN && what != CROWD_KEEP ) continue;
            float  above = 0.0f, below = 0.0f, best = 1e9f;
            size_t near = n;
            for ( size_t j = 0; j < n; ++j )
            {
                float dy = pos[j].y - pos[i].y, flat = std::hypot( pos[j].x - pos[i].x, pos[j].z - pos[i].z );
                if ( out.m_v[j].m_col[3] != cover || std::fabs( dy ) > 0.14f || flat > ( cover == CROWD_TOP && what == CROWD_LEGS ? 0.15f : 0.09f ) ) continue;
                above = std::max( above, dy );
                below = std::max( below, -dy );
                if ( float d = Vector3DistanceSqr( pos[i], pos[j] ); d < best ) best = d, near = j;
            }
            if ( near == n || above <= 0.0f ) continue;
            const float in = below > 0.004f ? 1.0f : what == CROWD_LEGS ? clampf( 1.0f - hemDrop( pos, out, cover, pos[i] ) / 0.07f, 0, 1 ) : 0.0f;
            for ( int q = 0; q < 20; ++q ) weight[i][q] += ( cloth[near][q] - weight[i][q] ) * in;
            if ( below <= 0.004f ) continue;
            for ( int c = 0; c < 3; ++c ) out.m_v[i].m_pos[c] -= ( what == CROWD_LEGS ? 0.03f : 0.018f ) * b.m_nrm[i * 3 + c];
        }
        for ( size_t i = 0; i < n; ++i )
        {
            CrowdVertex           &v = out.m_v[i];
            std::array<float, 20> &w = weight[i];
            int                    left = 255;
            for ( int j = 0; j < 4; ++j )
            {
                int best = 0;
                for ( int q = 1; q < 20; ++q )
                    if ( w[q] > w[best] ) best = q;
                v.m_ids[j] = (unsigned char)best;
                int part = j == 3 ? 0 : std::min( left, (int)std::lround( std::max( 0.0f, w[best] ) * 255 ) );
                v.m_wts[j] = (unsigned char)part;
                left -= part;
                w[best] = -1;
            }
            v.m_wts[0] = (unsigned char)( v.m_wts[0] + left );
        }
        std::vector<unsigned> all( b.m_idx.begin(), b.m_idx.end() );
        const size_t target[CrowdLevels] = { all.size(), 900, 320 };
        std::vector<unsigned> cut = all;
        for ( int l = 0; l < CrowdLevels; ++l )
        {
            if ( l > 0 ) cut = simplifyMesh( pos, cut, target[l] );
            out.m_i[l].assign( cut.begin(), cut.end() );
            printf( "  level %d: %d triangles\n", l, (int)cut.size() / 3 );
        }
    }
};

int toolBakeCrowd( const Options &opt )
{
    std::string out = opt.value( "--bake-crowd", "crowd.bin" ), looks = opt.value2( "--bake-crowd" );
    std::string library = opt.value( "--lib", "." ), people = opt.m_root + "/assets/models/people3d";
    SetConfigFlags( FLAG_WINDOW_HIDDEN );
    SetTraceLogLevel( LOG_WARNING );
    InitWindow( 64, 64, "Grave Prix" );
    CrowdFile file;
    std::vector<Transform> pose;
    std::vector<Matrix>    mats;
    for ( int k = 0; k < CrowdBodies; ++k )
    {
        std::string name = crowdBodyNames()[k];
        printf( "%s\n", name.c_str() );
        std::string glb = looks + "/look_" + name + ".glb";
        if ( !FileExists( glb.c_str() ) ) glb = people + "/look_" + name + ".glb";
        CrowdBaker q;
        if ( !q.load( glb, people, library ) )
        {
            printf( "cannot read %s\n", glb.c_str() );
            CloseWindow();
            return 1;
        }
        CrowdBodyFile body;
        q.mesh( body );
        file.m_body.push_back( body );
        if ( k == 0 )
        {
            int row = 0;
            for ( int c = 0; c < CrowdClips; ++c )
            {
                const SkinModel &sk = q.m_b.m_skin;
                float len = c == (int)CrowdClip::CHAT       ? sk.length( q.m_b.m_talk )
                            : c == (int)CrowdClip::FOLD     ? sk.length( q.m_b.m_idle2 )
                            : c == (int)CrowdClip::CALL     ? sk.length( q.m_phone )
                            : c == (int)CrowdClip::SIT      ? sk.length( q.m_sit )
                            : c == (int)CrowdClip::SIT_CHAT ? sk.length( q.m_sitTalk )
                            : c == (int)CrowdClip::OLA      ? 1.5f
                                                            : q.m_idle;
                file.m_length[c] = len;
                file.m_first[c] = row;
                file.m_count[c] = (int)std::ceil( len * Rate ) + 1;
                row += file.m_count[c];
                printf( "  clip %d: %.2f s, %d rows\n", c, len, file.m_count[c] );
            }
            file.m_rows = row;
        }
        size_t at = file.m_bones.size();
        file.m_bones.resize( at + (size_t)file.m_rows * CrowdBones * 12 );
        const Matrix flip = MatrixRotateY( PI );
        for ( int c = 0; c < CrowdClips; ++c )
            for ( int f = 0; f < file.m_count[c]; ++f )
            {
                float  t = file.m_length[c] * f / ( file.m_count[c] - 1 );
                Matrix carry[4];
                if ( c != (int)CrowdClip::OLA && f == file.m_count[c] - 1 ) t = 0;   // closed
                q.pose( (CrowdClip)c, t, pose, carry );
                q.m_b.m_skin.skin( pose, mats );
                unsigned short *row = &file.m_bones[at + (size_t)( file.m_first[c] + f ) * CrowdBones * 12];
                for ( int i = 0; i < CrowdBones; ++i )
                {
                    Matrix x = MatrixMultiply( i < 20 ? mats[(size_t)q.m_bone[i]] : carry[i - 20], flip );
                    const float v[12] = { x.m0, x.m4, x.m8, x.m12, x.m1, x.m5, x.m9, x.m13, x.m2, x.m6, x.m10, x.m14 };
                    for ( int j = 0; j < 12; ++j ) row[i * 12 + j] = half( v[j] );
                }
            }
    }
    bool ok = saveCrowd( out, file );
    printf( "%s: %d bodies, %d rows, %s\n", out.c_str(), (int)file.m_body.size(), file.m_rows, ok ? "written" : "FAILED" );
    CloseWindow();
    return ok ? 0 : 1;
}

}   // namespace grave
