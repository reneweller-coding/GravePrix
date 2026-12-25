/**
 * @file Simplify.h
 * @brief Fewer triangles for a skinned body seen from afar: edges collapse one by one, the cheapest first by the
 *        error they make (the quadric of the planes round each vertex), a vertex onto a neighbour, so every vertex
 *        that stays keeps its own texture coordinates and bone weights. The seams of the texture and the open borders
 *        keep their line: a vertex on a seam only moves along it.
 * @author Rene Weller
 */
#pragma once

#include <raylib.h>

#include <cstddef>
#include <vector>

namespace grave
{

/**
 * @brief Collapses a triangle mesh down to about a number of triangles.
 * @param[in] pos     the vertices' positions (vertices split at the texture's seams share a position)
 * @param[in] tris    three vertex indices per triangle
 * @param[in] target  about so many triangles at the end
 * @return the triangles that stay, three indices into pos each
 */
std::vector<unsigned> simplifyMesh( const std::vector<Vector3> &pos, const std::vector<unsigned> &tris, size_t target );

}   // namespace grave
