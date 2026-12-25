/**
 * @file Save.cpp
 * @brief The settings and the records.
 * @author Rene Weller
 */
#include "Save.h"

#include "Files.h"

#include <algorithm>
#include <fstream>
#include <sstream>

namespace grave
{

void Settings::load( const std::string &path )
{
    std::ifstream in( path );
    std::string   line;
    while ( std::getline( in, line ) )
    {
        if ( !line.empty() && line.back() == '\r' ) line.pop_back();
        std::istringstream ss( line );
        std::string        k;
        ss >> k;
        if ( k == "music" ) ss >> m_music;
        else if ( k == "effects" ) ss >> m_effects;
        else if ( k == "fullscreen" ) ss >> m_fullscreen;
        else if ( k == "window" ) ss >> m_width >> m_height;
        else if ( k == "fps" ) ss >> m_fps;
        else if ( k == "vsync" ) ss >> m_vsync;
        else if ( k == "quality" ) ss >> m_quality;
        else if ( k == "miniature" ) ss >> m_miniature;
        else if ( k == "language" ) ss >> m_language;
        else if ( k == "textsize" ) ss >> m_textSize;
        else if ( k == "rumble" ) ss >> m_rumble;
        else if ( k == "shake" ) ss >> m_shake;
        else if ( k == "zoom" ) ss >> m_zoom;
        else if ( k == "speech" ) ss >> m_speech;
        else if ( k == "hud" ) ss >> m_hud;
        else if ( k == "palette" ) ss >> m_palette;
        else if ( k == "tags" ) ss >> m_tags;
        else if ( k == "assist" ) ss >> m_assist;   // 0 / 1 from before the levels read as off / on
        else if ( k == "bind" ) m_binds.push_back( line );
        else if ( k == "pacenotes" ) ss >> m_paceNotes;
        else if ( k == "flight" ) ss >> m_flight;
        else if ( k == "stickaims" ) ss >> m_stickAims;
        else if ( k == "gunner" ) ss >> m_gunner;
        else if ( k == "paint" )
        {
            std::string l;
            std::getline( ss, l );
            readPaint( l, m_paint );
        }
        else if ( k == "racingline" ) ss >> m_racingLine;
        else if ( k == "gripwarn" ) ss >> m_gripWarn;
        else if ( k == "speed" ) ss >> m_speed;
        else if ( k == "lookdropped" ) ss >> m_lookDropped;
        else if ( k == "replay" ) ss >> m_replay;
        else if ( k == "punch" ) ss >> m_punch;
        else if ( k == "resolution" ) ss >> m_resolution;
    }
    m_assist = m_assist < 0 ? 0 : m_assist > 2 ? 2 : m_assist;
    m_miniature = m_miniature < 0 ? 0 : m_miniature > 2 ? 2 : m_miniature;
    m_punch = m_punch < 0 ? 0 : m_punch > 2 ? 2 : m_punch;
    m_resolution = m_resolution < 0 ? 0 : m_resolution > 2 ? 2 : m_resolution;
    m_speed = m_speed < 0.7f ? 0.7f : m_speed > 1.0f ? 1.0f : m_speed;
}

bool Settings::save( const std::string &path ) const
{
    FILE *f = beginWrite( path );
    if ( !f ) return false;
    fprintf( f, "music %.2f\neffects %.2f\nfullscreen %d\nwindow %d %d\nfps %d\nvsync %d\nquality %d\n", m_music, m_effects,
             m_fullscreen ? 1 : 0, m_width, m_height, m_fps, m_vsync ? 1 : 0, m_quality );
    fprintf( f, "miniature %d\n", m_miniature );
    if ( !m_language.empty() ) fprintf( f, "language %s\n", m_language.c_str() );
    fprintf( f, "textsize %.2f\nrumble %d\nshake %.2f\nzoom %.2f\nspeech %d\n", m_textSize, m_rumble ? 1 : 0, m_shake, m_zoom,
             m_speech ? 1 : 0 );
    fprintf( f, "hud %.2f\npalette %d\ntags %d\nassist %d\n", m_hud, m_palette, m_tags ? 1 : 0, m_assist );
    for ( const std::string &b : m_binds ) fprintf( f, "%s\n", b.c_str() );
    fprintf( f, "pacenotes %d\nflight %d\nstickaims %d\ngunner %d\npaint %s\n", m_paceNotes ? 1 : 0, m_flight, m_stickAims ? 1 : 0, m_gunner ? 1 : 0, paintText( m_paint ).c_str() );
    fprintf( f, "racingline %d\ngripwarn %d\nspeed %.2f\n", m_racingLine ? 1 : 0, m_gripWarn ? 1 : 0, m_speed );
    fprintf( f, "lookdropped %d\nreplay %d\npunch %d\nresolution %d\n", m_lookDropped ? 1 : 0, m_replay ? 1 : 0, m_punch, m_resolution );
    return endWrite( f, path );
}

void Records::load( const std::string &path )
{
    std::ifstream in( path );
    std::string   line;
    while ( std::getline( in, line ) )
    {
        std::istringstream ss( line );
        std::string        k;
        ss >> k;
        if ( k == "lap" )
        {
            std::string t;
            float       s = 0;
            ss >> t >> s;
            if ( s > 0 ) m_bestLap[t] = s;
        }
        else if ( k == "wins" ) ss >> m_quickWins >> m_derbyWins >> m_careersWon;
        else if ( k == "tour" ) ss >> m_tourBest;
        else if ( k == "award" )
        {
            std::string a;
            if ( ss >> a ) m_awards.insert( a );
        }
        else if ( k == "count" )
        {
            std::string a;
            int         n = 0;
            if ( ss >> a >> n ) m_count[a] = n;
        }
        else if ( k == "seen" )
        {
            std::string a;
            if ( ss >> a ) m_seen.insert( a );
        }
        else if ( k == "day" )
        {
            DayRun d;
            if ( ss >> d.m_day >> d.m_time >> d.m_place >> d.m_wrecks >> d.m_difficulty && d.m_time > 0 ) m_days.push_back( d );
        }
        else if ( k == "tutorial" ) ss >> m_tutorial;
    }
}

int Records::addDay( const DayRun &r )
{
    m_days.push_back( r );
    std::stable_sort( m_days.begin(), m_days.end(), []( const DayRun &a, const DayRun &b ) { return a.m_day != b.m_day ? a.m_day > b.m_day : a.m_time < b.m_time; } );
    int                 rank = -1, at = 0;
    std::vector<DayRun> kept;
    for ( size_t i = 0; i < m_days.size(); ++i )
    {
        const DayRun &d = m_days[i];
        at = i > 0 && m_days[i - 1].m_day == d.m_day ? at + 1 : 0;
        if ( at >= (int)( d.m_day == r.m_day ? DayRuns : 1 ) ) continue;
        if ( rank < 0 && d.m_day == r.m_day && d.m_time == r.m_time && d.m_place == r.m_place && d.m_wrecks == r.m_wrecks ) rank = at;
        kept.push_back( d );
    }
    if ( kept.size() > 400 ) kept.resize( 400 );
    m_days = kept;
    return rank;
}

bool Records::save( const std::string &path ) const
{
    FILE *f = beginWrite( path );
    if ( !f ) return false;
    fprintf( f, "wins %d %d %d\ntour %d\n", m_quickWins, m_derbyWins, m_careersWon, m_tourBest );
    for ( const auto &[t, s] : m_bestLap ) fprintf( f, "lap %s %.3f\n", t.c_str(), s );
    for ( const DayRun &d : m_days ) fprintf( f, "day %u %.3f %d %d %d\n", d.m_day, d.m_time, d.m_place, d.m_wrecks, d.m_difficulty );
    fprintf( f, "tutorial %d\n", m_tutorial ? 1 : 0 );
    for ( const std::string &a : m_awards ) fprintf( f, "award %s\n", a.c_str() );
    for ( const auto &[a, n] : m_count ) fprintf( f, "count %s %d\n", a.c_str(), n );
    for ( const std::string &a : m_seen ) fprintf( f, "seen %s\n", a.c_str() );
    return endWrite( f, path );
}

}   // namespace grave
