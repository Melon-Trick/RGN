//
// Copyright (c) 2009-2010 Mikko Mononen memon@inside.org
// Substantially modified by RGN contributors in 2026.
//
// This software is provided 'as-is', without any express or implied
// warranty.  In no event will the authors be held liable for any damages
// arising from the use of this software.
// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:
// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.
//
#ifndef RGN_GROUND_QUERY_MESH_H
#define RGN_GROUND_QUERY_MESH_H

#include "ground_query_status.h"

// Undefine (or define in a build config) the following line to use 64bit polyref.
// Generally not needed, useful for very large worlds.
// Note: tiles build using 32bit refs are not compatible with 64bit refs!
//#define RGN_GROUND_QUERY_POLYREF64 1

#include <stdint.h>
#include <cstddef>

// Note: If you want to use 64-bit refs, change the types of both rgnGroundQueryPolyRef & rgnGroundQueryTileRef.
// It is also recommended that you change rgnGroundQueryHashRef() to a proper 64-bit hash.

/// A handle to a polygon within a navigation mesh tile.
/// @ingroup rgn_ground_query
#ifdef RGN_GROUND_QUERY_POLYREF64
static const unsigned int RGN_GROUND_QUERY_SALT_BITS = 16;
static const unsigned int RGN_GROUND_QUERY_TILE_BITS = 28;
static const unsigned int RGN_GROUND_QUERY_POLY_BITS = 20;
typedef uint64_t rgnGroundQueryPolyRef;
#else
typedef unsigned int rgnGroundQueryPolyRef;
#endif

/// A handle to a tile within a navigation mesh.
/// @ingroup rgn_ground_query
#ifdef RGN_GROUND_QUERY_POLYREF64
typedef uint64_t rgnGroundQueryTileRef;
#else
typedef unsigned int rgnGroundQueryTileRef;
#endif

/// The maximum number of vertices per navigation polygon.
/// @ingroup rgn_ground_query
static const int RGN_GROUND_QUERY_VERTS_PER_POLYGON = 6;

/// @{
/// @name Tile Serialization Constants
/// These constants are used to detect whether a navigation tile's data
/// and state format is compatible with the current build.
///

/// A magic number used to detect compatibility of navigation tile data.
static const int RGN_GROUND_QUERY_NAVMESH_MAGIC = static_cast<int>((static_cast<unsigned int>('D') << 24U) | (static_cast<unsigned int>('N') << 16U) | (static_cast<unsigned int>('A') << 8U) | static_cast<unsigned int>('V'));

/// A version number used to detect compatibility of navigation tile data.
static const int RGN_GROUND_QUERY_NAVMESH_VERSION = 7;

/// A magic number used to detect the compatibility of navigation tile states.
static const int RGN_GROUND_QUERY_NAVMESH_STATE_MAGIC = static_cast<int>((static_cast<unsigned int>('D') << 24U) | (static_cast<unsigned int>('N') << 16U) | (static_cast<unsigned int>('M') << 8U) | static_cast<unsigned int>('S'));

/// A version number used to detect compatibility of navigation tile states.
static const int RGN_GROUND_QUERY_NAVMESH_STATE_VERSION = 1;

/// @}

/// A flag that indicates that an entity links to an external entity.
/// (E.g. A polygon edge is a portal that links to another polygon.)
static const unsigned short RGN_GROUND_QUERY_EXT_LINK = 0x8000;

/// A value that indicates the entity does not link to anything.
static const unsigned int RGN_GROUND_QUERY_NULL_LINK = 0xffffffff;

/// A flag that indicates that an off-mesh connection can be traversed in both directions. (Is bidirectional.)
static const unsigned int RGN_GROUND_QUERY_OFFMESH_CON_BIDIR = 1;

/// The maximum number of user defined area ids.
/// @ingroup rgn_ground_query
static const int RGN_GROUND_QUERY_MAX_AREAS = 64;

/// Tile flags used for various functions and fields.
/// For an example, see rgnGroundQueryNavMesh::addTile().
enum rgnGroundQueryTileFlags
{
	/// The navigation mesh owns the tile memory and is responsible for freeing it.
	RGN_GROUND_QUERY_TILE_FREE_DATA = 0x01
};

/// Vertex flags returned by rgnGroundQueryNavMeshQuery::findStraightPath.
enum rgnGroundQueryStraightPathFlags
{
	RGN_GROUND_QUERY_STRAIGHTPATH_START = 0x01,				///< The vertex is the start position in the path.
	RGN_GROUND_QUERY_STRAIGHTPATH_END = 0x02,					///< The vertex is the end position in the path.
	RGN_GROUND_QUERY_STRAIGHTPATH_OFFMESH_CONNECTION = 0x04	///< The vertex is the start of an off-mesh connection.
};

/// Options for rgnGroundQueryNavMeshQuery::findStraightPath.
enum rgnGroundQueryStraightPathOptions
{
	RGN_GROUND_QUERY_STRAIGHTPATH_AREA_CROSSINGS = 0x01,	///< Add a vertex at every polygon edge crossing where area changes.
	RGN_GROUND_QUERY_STRAIGHTPATH_ALL_CROSSINGS = 0x02	///< Add a vertex at every polygon edge crossing.
};


/// Options for rgnGroundQueryNavMeshQuery::initSlicedFindPath and updateSlicedFindPath
enum rgnGroundQueryFindPathOptions
{
	RGN_GROUND_QUERY_FINDPATH_ANY_ANGLE	= 0x02		///< use raycasts during pathfind to "shortcut" (raycast still consider costs)
};

/// Options for rgnGroundQueryNavMeshQuery::raycast
enum rgnGroundQueryRaycastOptions
{
	RGN_GROUND_QUERY_RAYCAST_USE_COSTS = 0x01		///< Raycast should calculate movement cost along the ray and fill RaycastHit::cost
};

enum rgnGroundQueryDetailTriEdgeFlags
{
	RGN_GROUND_QUERY_DETAIL_EDGE_BOUNDARY = 0x01		///< Detail triangle edge is part of the poly boundary
};


/// Limit raycasting during any angle pahfinding
/// The limit is given as a multiple of the character radius
static const float RGN_GROUND_QUERY_RAY_CAST_LIMIT_PROPORTIONS = 50.0f;

/// Flags representing the type of a navigation mesh polygon.
enum rgnGroundQueryPolyTypes
{
	/// The polygon is a standard convex polygon that is part of the surface of the mesh.
	RGN_GROUND_QUERY_POLYTYPE_GROUND = 0,
	/// The polygon is an off-mesh connection consisting of two vertices.
	RGN_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION = 1
};


/// Defines a polygon within a rgnGroundQueryMeshTile object.
/// @ingroup rgn_ground_query
struct rgnGroundQueryPoly
{
	/// Index to first link in linked list. (Or #RGN_GROUND_QUERY_NULL_LINK if there is no link.)
	unsigned int firstLink;

	/// The indices of the polygon's vertices.
	/// The actual vertices are located in rgnGroundQueryMeshTile::verts.
	unsigned short verts[RGN_GROUND_QUERY_VERTS_PER_POLYGON];

	/// Packed data representing neighbor polygons references and flags for each edge.
	unsigned short neis[RGN_GROUND_QUERY_VERTS_PER_POLYGON];

	/// The user defined polygon flags.
	unsigned short flags;

	/// The number of vertices in the polygon.
	unsigned char vertCount;

	/// The bit packed area id and polygon type.
	/// @note Use the structure's set and get methods to access this value.
	unsigned char areaAndtype;

	/// Sets the user defined area id. [Limit: < #RGN_GROUND_QUERY_MAX_AREAS]
	inline void setArea(unsigned char a) { areaAndtype = static_cast<unsigned char>((static_cast<unsigned int>(areaAndtype) & 0xc0U) | (static_cast<unsigned int>(a) & 0x3fU)); }

	/// Sets the polygon type. (See: #rgnGroundQueryPolyTypes.)
	inline void setType(unsigned char t) { areaAndtype = static_cast<unsigned char>((static_cast<unsigned int>(areaAndtype) & 0x3fU) | (static_cast<unsigned int>(t) << 6U)); }

	/// Gets the user defined area id.
	inline unsigned char getArea() const { return static_cast<unsigned char>(static_cast<unsigned int>(areaAndtype) & 0x3fU); }

	/// Gets the polygon type. (See: #rgnGroundQueryPolyTypes)
	inline unsigned char getType() const { return static_cast<unsigned char>(static_cast<unsigned int>(areaAndtype) >> 6U); }
};

/// Defines the location of detail sub-mesh data within a rgnGroundQueryMeshTile.
struct rgnGroundQueryPolyDetail
{
	unsigned int vertBase;			///< The offset of the vertices in the rgnGroundQueryMeshTile::detailVerts array.
	unsigned int triBase;			///< The offset of the triangles in the rgnGroundQueryMeshTile::detailTris array.
	unsigned char vertCount;		///< The number of vertices in the sub-mesh.
	unsigned char triCount;			///< The number of triangles in the sub-mesh.
};

/// Defines a link between polygons.
/// @note This structure is rarely if ever used by the end user.
/// @see rgnGroundQueryMeshTile
struct rgnGroundQueryLink
{
	rgnGroundQueryPolyRef ref;					///< Neighbour reference. (The neighbor that is linked to.)
	unsigned int next;				///< Index of the next link.
	unsigned char edge;				///< Index of the polygon edge that owns this link.
	unsigned char side;				///< If a boundary link, defines on which side the link is.
	unsigned char bmin;				///< If a boundary link, defines the minimum sub-edge area.
	unsigned char bmax;				///< If a boundary link, defines the maximum sub-edge area.
};

/// Bounding volume node.
/// @note This structure is rarely if ever used by the end user.
/// @see rgnGroundQueryMeshTile
struct rgnGroundQueryBVNode
{
	unsigned short bmin[3];			///< Minimum bounds of the node's AABB. [(x, y, z)]
	unsigned short bmax[3];			///< Maximum bounds of the node's AABB. [(x, y, z)]
	int i;							///< The node's index. (Negative for escape sequence.)
};

/// Defines an navigation mesh off-mesh connection within a rgnGroundQueryMeshTile object.
/// An off-mesh connection is a user defined traversable connection made up to two vertices.
struct rgnGroundQueryOffMeshConnection
{
	/// The endpoints of the connection. [(ax, ay, az, bx, by, bz)]
	float pos[6];

	/// The radius of the endpoints. [Limit: >= 0]
	float rad;		

	/// The polygon reference of the connection within the tile.
	unsigned short poly;

	/// Link flags. 
	/// @note These are not the connection's user defined flags. Those are assigned via the 
	/// connection's rgnGroundQueryPoly definition. These are link flags used for internal purposes.
	unsigned char flags;

	/// End point side.
	unsigned char side;

	/// The id of the offmesh connection. (User assigned when the navigation mesh is built.)
	unsigned int userId;
};

/// Provides high level information related to a rgnGroundQueryMeshTile object.
/// @ingroup rgn_ground_query
struct rgnGroundQueryMeshHeader
{
	int magic;				///< Tile magic number. (Used to identify the data format.)
	int version;			///< Tile data format version number.
	int x;					///< The x-position of the tile within the rgnGroundQueryNavMesh tile grid. (x, y, layer)
	int y;					///< The y-position of the tile within the rgnGroundQueryNavMesh tile grid. (x, y, layer)
	int layer;				///< The layer of the tile within the rgnGroundQueryNavMesh tile grid. (x, y, layer)
	unsigned int userId;	///< The user defined id of the tile.
	int polyCount;			///< The number of polygons in the tile.
	int vertCount;			///< The number of vertices in the tile.
	int maxLinkCount;		///< The number of allocated links.
	int detailMeshCount;	///< The number of sub-meshes in the detail mesh.
	
	/// The number of unique vertices in the detail mesh. (In addition to the polygon vertices.)
	int detailVertCount;
	
	int detailTriCount;			///< The number of triangles in the detail mesh.
	int bvNodeCount;			///< The number of bounding volume nodes. (Zero if bounding volumes are disabled.)
	int offMeshConCount;		///< The number of off-mesh connections.
	int offMeshBase;			///< The index of the first polygon which is an off-mesh connection.
	float walkableHeight;		///< The height of the agents using the tile.
	float walkableRadius;		///< The radius of the agents using the tile.
	float walkableClimb;		///< The maximum climb height of the agents using the tile.
	float bmin[3];				///< The minimum bounds of the tile's AABB. [(x, y, z)]
	float bmax[3];				///< The maximum bounds of the tile's AABB. [(x, y, z)]
	
	/// The bounding volume quantization factor. 
	float bvQuantFactor;
};

/// Defines a navigation mesh tile.
/// @ingroup rgn_ground_query
struct rgnGroundQueryMeshTile
{
	unsigned int salt;					///< Counter describing modifications to the tile.

	unsigned int linksFreeList;			///< Index to the next free link.
	rgnGroundQueryMeshHeader* header;				///< The tile header.
	rgnGroundQueryPoly* polys;						///< The tile polygons. [Size: rgnGroundQueryMeshHeader::polyCount]
	float* verts;						///< The tile vertices. [(x, y, z) * rgnGroundQueryMeshHeader::vertCount]
	rgnGroundQueryLink* links;						///< The tile links. [Size: rgnGroundQueryMeshHeader::maxLinkCount]
	rgnGroundQueryPolyDetail* detailMeshes;			///< The tile's detail sub-meshes. [Size: rgnGroundQueryMeshHeader::detailMeshCount]
	
	/// The detail mesh's unique vertices. [(x, y, z) * rgnGroundQueryMeshHeader::detailVertCount]
	float* detailVerts;	

	/// The detail mesh's triangles. [(vertA, vertB, vertC, triFlags) * rgnGroundQueryMeshHeader::detailTriCount].
	/// See rgnGroundQueryDetailTriEdgeFlags and rgnGroundQueryGetDetailTriEdgeFlags.
	unsigned char* detailTris;	

	/// The tile bounding volume nodes. [Size: rgnGroundQueryMeshHeader::bvNodeCount]
	/// (Will be null if bounding volumes are disabled.)
	rgnGroundQueryBVNode* bvTree;

	rgnGroundQueryOffMeshConnection* offMeshCons;		///< The tile off-mesh connections. [Size: rgnGroundQueryMeshHeader::offMeshConCount]
		
	unsigned char* data;					///< The tile data. (Not directly accessed under normal situations.)
	int dataSize;							///< Size of the tile data.
	int flags;								///< Tile flags. (See: #rgnGroundQueryTileFlags)
	rgnGroundQueryMeshTile* next;						///< The next free tile, or the next tile in the spatial grid.
};

/// Get flags for edge in detail triangle.
/// @param[in]	triFlags		The flags for the triangle (last component of detail vertices above).
/// @param[in]	edgeIndex		The index of the first vertex of the edge. For instance, if 0,
///								returns flags for edge AB.
inline int rgnGroundQueryGetDetailTriEdgeFlags(unsigned char triFlags, int edgeIndex)
{
	return static_cast<int>((static_cast<unsigned int>(triFlags) >> (static_cast<unsigned int>(edgeIndex) * 2U)) & 0x3U);
}

/// Configuration parameters used to define multi-tile navigation meshes.
/// The values are used to allocate space during the initialization of a navigation mesh.
/// @see rgnGroundQueryNavMesh::init()
/// @ingroup rgn_ground_query
struct rgnGroundQueryNavMeshParams
{
	float orig[3];					///< The world space origin of the navigation mesh's tile space. [(x, y, z)]
	float tileWidth;				///< The width of each tile. (Along the x-axis.)
	float tileHeight;				///< The height of each tile. (Along the z-axis.)
	int maxTiles;					///< The maximum number of tiles the navigation mesh can contain. This and maxPolys are used to calculate how many bits are needed to identify tiles and polygons uniquely.
	int maxPolys;					///< The maximum number of polygons each tile can contain. This and maxTiles are used to calculate how many bits are needed to identify tiles and polygons uniquely.
};

/// A navigation mesh based on tiles of convex polygons.
/// @ingroup rgn_ground_query
class rgnGroundQueryNavMesh
{
public:
	rgnGroundQueryNavMesh();
	~rgnGroundQueryNavMesh();
	rgnGroundQueryNavMesh(const rgnGroundQueryNavMesh&) = delete;
	rgnGroundQueryNavMesh& operator=(const rgnGroundQueryNavMesh&) = delete;
	rgnGroundQueryNavMesh(rgnGroundQueryNavMesh&&) = delete;
	rgnGroundQueryNavMesh& operator=(rgnGroundQueryNavMesh&&) = delete;

	/// @{
	/// @name Initialization and Tile Management

	/// Initializes the navigation mesh for tiled use.
	///  @param[in]	params		Initialization parameters.
	/// @return The status flags for the operation.
	rgnGroundQueryStatus init(const rgnGroundQueryNavMeshParams* params);

	/// Initializes the navigation mesh for single tile use.
	///  @param[in]	data		Data of the new tile. (See: #rgnGroundQueryCreateNavMeshData)
	///  @param[in]	dataSize	The data size of the new tile.
	///  @param[in]	flags		The tile flags. (See: #rgnGroundQueryTileFlags)
	/// @return The status flags for the operation.
	///  @see rgnGroundQueryCreateNavMeshData
	rgnGroundQueryStatus init(unsigned char* data, int dataSize, int flags);
	
	/// The navigation mesh initialization params.
	const rgnGroundQueryNavMeshParams* getParams() const;

	/// Adds a tile to the navigation mesh.
	///  @param[in]		data		Data for the new tile mesh. (See: #rgnGroundQueryCreateNavMeshData)
	///  @param[in]		dataSize	Data size of the new tile mesh.
	///  @param[in]		flags		Tile flags. (See: #rgnGroundQueryTileFlags)
	///  @param[in]		lastRef		The desired reference for the tile. (When reloading a tile.) [opt] [Default: 0]
	///  @param[out]	result		The tile reference. (If the tile was succesfully added.) [opt]
	/// @return The status flags for the operation.
	rgnGroundQueryStatus addTile(unsigned char* data, int dataSize, int flags, rgnGroundQueryTileRef lastRef, rgnGroundQueryTileRef* result);
	
	/// Removes the specified tile from the navigation mesh.
	///  @param[in]		ref			The reference of the tile to remove.
	///  @param[out]	data		Data associated with deleted tile.
	///  @param[out]	dataSize	Size of the data associated with deleted tile.
	/// @return The status flags for the operation.
	rgnGroundQueryStatus removeTile(rgnGroundQueryTileRef ref, unsigned char** data, int* dataSize);

	/// @}

	/// @{
	/// @name Query Functions

	/// Calculates the tile grid location for the specified world position.
	///  @param[in]	pos  The world position for the query. [(x, y, z)]
	///  @param[out]	tx		The tile's x-location. (x, y)
	///  @param[out]	ty		The tile's y-location. (x, y)
	void calcTileLoc(const float* pos, int* tx, int* ty) const;

	/// Gets the tile at the specified grid location.
	///  @param[in]	x		The tile's x-location. (x, y, layer)
	///  @param[in]	y		The tile's y-location. (x, y, layer)
	///  @param[in]	layer	The tile's layer. (x, y, layer)
	/// @return The tile, or null if the tile does not exist.
	const rgnGroundQueryMeshTile* getTileAt(int x, int y, int layer) const;

	/// Gets all tiles at the specified grid location. (All layers.)
	///  @param[in]		x			The tile's x-location. (x, y)
	///  @param[in]		y			The tile's y-location. (x, y)
	///  @param[out]	tiles		A pointer to an array of tiles that will hold the result.
	///  @param[in]		maxTiles	The maximum tiles the tiles parameter can hold.
	/// @return The number of tiles returned in the tiles array.
	int getTilesAt(int x, int y,
				   rgnGroundQueryMeshTile const** tiles, int maxTiles) const;
	
	/// Gets the tile reference for the tile at specified grid location.
	///  @param[in]	x		The tile's x-location. (x, y, layer)
	///  @param[in]	y		The tile's y-location. (x, y, layer)
	///  @param[in]	layer	The tile's layer. (x, y, layer)
	/// @return The tile reference of the tile, or 0 if there is none.
	rgnGroundQueryTileRef getTileRefAt(int x, int y, int layer) const;

	/// Gets the tile reference for the specified tile.
	///  @param[in]	tile	The tile.
	/// @return The tile reference of the tile.
	rgnGroundQueryTileRef getTileRef(const rgnGroundQueryMeshTile* tile) const;

	/// Gets the tile for the specified tile reference.
	///  @param[in]	ref		The tile reference of the tile to retrieve.
	/// @return The tile for the specified reference, or null if the 
	///		reference is invalid.
	const rgnGroundQueryMeshTile* getTileByRef(rgnGroundQueryTileRef ref) const;
	
	/// The maximum number of tiles supported by the navigation mesh.
	/// @return The maximum number of tiles supported by the navigation mesh.
	int getMaxTiles() const;
	/// Owned payload, including this object, lookup arrays and adopted tile buffers; excludes allocator metadata.
	std::size_t retainedBytes() const noexcept;
	
	/// Gets the tile at the specified index.
	///  @param[in]	i		The tile index. [Limit: 0 >= index < #getMaxTiles()]
	/// @return The tile at the specified index.
	const rgnGroundQueryMeshTile* getTile(int i) const;

	/// Gets the tile and polygon for the specified polygon reference.
	///  @param[in]		ref		The reference for the a polygon.
	///  @param[out]	tile	The tile containing the polygon.
	///  @param[out]	poly	The polygon.
	/// @return The status flags for the operation.
	rgnGroundQueryStatus getTileAndPolyByRef(rgnGroundQueryPolyRef ref, const rgnGroundQueryMeshTile** tile, const rgnGroundQueryPoly** poly) const;
	
	/// Returns the tile and polygon for the specified polygon reference.
	///  @param[in]		ref		A known valid reference for a polygon.
	///  @param[out]	tile	The tile containing the polygon.
	///  @param[out]	poly	The polygon.
	void getTileAndPolyByRefUnsafe(rgnGroundQueryPolyRef ref, const rgnGroundQueryMeshTile** tile, const rgnGroundQueryPoly** poly) const;

	/// Checks the validity of a polygon reference.
	///  @param[in]	ref		The polygon reference to check.
	/// @return True if polygon reference is valid for the navigation mesh.
	bool isValidPolyRef(rgnGroundQueryPolyRef ref) const;
	
	/// Gets the polygon reference for the tile's base polygon.
	///  @param[in]	tile		The tile.
	/// @return The polygon reference for the base polygon in the specified tile.
	rgnGroundQueryPolyRef getPolyRefBase(const rgnGroundQueryMeshTile* tile) const;
	
	/// Gets the endpoints for an off-mesh connection, ordered by "direction of travel".
	///  @param[in]		prevRef		The reference of the polygon before the connection.
	///  @param[in]		polyRef		The reference of the off-mesh connection polygon.
	///  @param[out]	startPos	The start position of the off-mesh connection. [(x, y, z)]
	///  @param[out]	endPos		The end position of the off-mesh connection. [(x, y, z)]
	/// @return The status flags for the operation.
	rgnGroundQueryStatus getOffMeshConnectionPolyEndPoints(rgnGroundQueryPolyRef prevRef, rgnGroundQueryPolyRef polyRef, float* startPos, float* endPos) const;

	/// Gets the specified off-mesh connection.
	///  @param[in]	ref		The polygon reference of the off-mesh connection.
	/// @return The specified off-mesh connection, or null if the polygon reference is not valid.
	const rgnGroundQueryOffMeshConnection* getOffMeshConnectionByRef(rgnGroundQueryPolyRef ref) const;

    /// Canonicalize a finite Y-up point on its selected detailed Ground polygon.
    /// Supported XZ is kept; height is recomputed there. Otherwise search only the existing
    /// bounded adjacent-float neighborhood. No tolerance, floor search, allocation or callback.
    /// Returns false without changing the point if the polygon/representation is unsupported.
    /// For d detail triangles this takes O(d) time, O(1) auxiliary/retained space; the fixed
    /// ULP search bound is included. Caller owns publication and any endpoint-radius admission.
    [[nodiscard]] bool roundSurfacePoint(rgnGroundQueryPolyRef reference, float* coordinates) const;
	
	/// @}

	/// @{
	/// @name State Management
	/// These functions do not effect #rgnGroundQueryTileRef or #rgnGroundQueryPolyRef's.

	/// Sets the user defined flags for the specified polygon.
	///  @param[in]	ref		The polygon reference.
	///  @param[in]	flags	The new flags for the polygon.
	/// @return The status flags for the operation.
	rgnGroundQueryStatus setPolyFlags(rgnGroundQueryPolyRef ref, unsigned short flags);

	/// Gets the user defined flags for the specified polygon.
	///  @param[in]		ref				The polygon reference.
	///  @param[out]	resultFlags		The polygon flags.
	/// @return The status flags for the operation.
	rgnGroundQueryStatus getPolyFlags(rgnGroundQueryPolyRef ref, unsigned short* resultFlags) const;

	/// Sets the user defined area for the specified polygon.
	///  @param[in]	ref		The polygon reference.
	///  @param[in]	area	The new area id for the polygon. [Limit: < #RGN_GROUND_QUERY_MAX_AREAS]
	/// @return The status flags for the operation.
	rgnGroundQueryStatus setPolyArea(rgnGroundQueryPolyRef ref, unsigned char area);

	/// Gets the user defined area for the specified polygon.
	///  @param[in]		ref			The polygon reference.
	///  @param[out]	resultArea	The area id for the polygon.
	/// @return The status flags for the operation.
	rgnGroundQueryStatus getPolyArea(rgnGroundQueryPolyRef ref, unsigned char* resultArea) const;

	/// Gets the size of the buffer required by #storeTileState to store the specified tile's state.
	///  @param[in]	tile	The tile.
	/// @return The size of the buffer required to store the state.
	int getTileStateSize(const rgnGroundQueryMeshTile* tile) const;
	
	/// Stores the non-structural state of the tile in the specified buffer. (Flags, area ids, etc.)
	///  @param[in]		tile			The tile.
	///  @param[out]	data			The buffer to store the tile's state in.
	///  @param[in]		maxDataSize		The size of the data buffer. [Limit: >= #getTileStateSize]
	/// @return The status flags for the operation.
	rgnGroundQueryStatus storeTileState(const rgnGroundQueryMeshTile* tile, unsigned char* data, int maxDataSize) const;
	
	/// Restores the state of the tile.
	///  @param[in]	tile			The tile.
	///  @param[in]	data			The new state. (Obtained from #storeTileState.)
	///  @param[in]	maxDataSize		The size of the state within the data buffer.
	/// @return The status flags for the operation.
	rgnGroundQueryStatus restoreTileState(
		rgnGroundQueryMeshTile* tile, const unsigned char* data, int maxDataSize) const;
	
	/// @}

	/// @{
	/// @name Encoding and Decoding
	/// These functions are generally meant for internal use only.

	/// Derives a standard polygon reference.
	///  @note This function is generally meant for internal use only.
	///  @param[in]	salt	The tile's salt value.
	///  @param[in]	it		The index of the tile.
	///  @param[in]	ip		The index of the polygon within the tile.
	inline rgnGroundQueryPolyRef encodePolyId(unsigned int salt, unsigned int it, unsigned int ip) const
	{
#ifdef RGN_GROUND_QUERY_POLYREF64
		return (static_cast<rgnGroundQueryPolyRef>(salt) << (RGN_GROUND_QUERY_POLY_BITS+RGN_GROUND_QUERY_TILE_BITS))
			| (static_cast<rgnGroundQueryPolyRef>(it) << RGN_GROUND_QUERY_POLY_BITS)
			| static_cast<rgnGroundQueryPolyRef>(ip);
#else
		return (static_cast<rgnGroundQueryPolyRef>(salt) << (m_polyBits+m_tileBits))
			| (static_cast<rgnGroundQueryPolyRef>(it) << m_polyBits)
			| static_cast<rgnGroundQueryPolyRef>(ip);
#endif
	}
	
	/// Decodes a standard polygon reference.
	///  @note This function is generally meant for internal use only.
	///  @param[in]	ref   The polygon reference to decode.
	///  @param[out]	salt	The tile's salt value.
	///  @param[out]	it		The index of the tile.
	///  @param[out]	ip		The index of the polygon within the tile.
	///  @see #encodePolyId
	inline void decodePolyId(rgnGroundQueryPolyRef ref, unsigned int& salt, unsigned int& it, unsigned int& ip) const
	{
#ifdef RGN_GROUND_QUERY_POLYREF64
		const rgnGroundQueryPolyRef saltMask = (rgnGroundQueryPolyRef{1}<<RGN_GROUND_QUERY_SALT_BITS)-1;
		const rgnGroundQueryPolyRef tileMask = (rgnGroundQueryPolyRef{1}<<RGN_GROUND_QUERY_TILE_BITS)-1;
		const rgnGroundQueryPolyRef polyMask = (rgnGroundQueryPolyRef{1}<<RGN_GROUND_QUERY_POLY_BITS)-1;
		salt = static_cast<unsigned int>((ref >> (RGN_GROUND_QUERY_POLY_BITS+RGN_GROUND_QUERY_TILE_BITS)) & saltMask);
		it = static_cast<unsigned int>((ref >> RGN_GROUND_QUERY_POLY_BITS) & tileMask);
		ip = static_cast<unsigned int>(ref & polyMask);
#else
		const rgnGroundQueryPolyRef saltMask = (rgnGroundQueryPolyRef{1}<<m_saltBits)-1;
		const rgnGroundQueryPolyRef tileMask = (rgnGroundQueryPolyRef{1}<<m_tileBits)-1;
		const rgnGroundQueryPolyRef polyMask = (rgnGroundQueryPolyRef{1}<<m_polyBits)-1;
		salt = static_cast<unsigned int>((ref >> (m_polyBits+m_tileBits)) & saltMask);
		it = static_cast<unsigned int>((ref >> m_polyBits) & tileMask);
		ip = static_cast<unsigned int>(ref & polyMask);
#endif
	}

	/// Extracts a tile's salt value from the specified polygon reference.
	///  @note This function is generally meant for internal use only.
	///  @param[in]	ref		The polygon reference.
	///  @see #encodePolyId
	inline unsigned int decodePolyIdSalt(rgnGroundQueryPolyRef ref) const
	{
#ifdef RGN_GROUND_QUERY_POLYREF64
		const rgnGroundQueryPolyRef saltMask = (rgnGroundQueryPolyRef{1}<<RGN_GROUND_QUERY_SALT_BITS)-1;
		return static_cast<unsigned int>((ref >> (RGN_GROUND_QUERY_POLY_BITS+RGN_GROUND_QUERY_TILE_BITS)) & saltMask);
#else
		const rgnGroundQueryPolyRef saltMask = (rgnGroundQueryPolyRef{1}<<m_saltBits)-1;
		return static_cast<unsigned int>((ref >> (m_polyBits+m_tileBits)) & saltMask);
#endif
	}
	
	/// Extracts the tile's index from the specified polygon reference.
	///  @note This function is generally meant for internal use only.
	///  @param[in]	ref		The polygon reference.
	///  @see #encodePolyId
	inline unsigned int decodePolyIdTile(rgnGroundQueryPolyRef ref) const
	{
#ifdef RGN_GROUND_QUERY_POLYREF64
		const rgnGroundQueryPolyRef tileMask = (rgnGroundQueryPolyRef{1}<<RGN_GROUND_QUERY_TILE_BITS)-1;
		return static_cast<unsigned int>((ref >> RGN_GROUND_QUERY_POLY_BITS) & tileMask);
#else
		const rgnGroundQueryPolyRef tileMask = (rgnGroundQueryPolyRef{1}<<m_tileBits)-1;
		return static_cast<unsigned int>((ref >> m_polyBits) & tileMask);
#endif
	}
	
	/// Extracts the polygon's index (within its tile) from the specified polygon reference.
	///  @note This function is generally meant for internal use only.
	///  @param[in]	ref		The polygon reference.
	///  @see #encodePolyId
	inline unsigned int decodePolyIdPoly(rgnGroundQueryPolyRef ref) const
	{
#ifdef RGN_GROUND_QUERY_POLYREF64
		const rgnGroundQueryPolyRef polyMask = (rgnGroundQueryPolyRef{1}<<RGN_GROUND_QUERY_POLY_BITS)-1;
		return static_cast<unsigned int>(ref & polyMask);
#else
		const rgnGroundQueryPolyRef polyMask = (rgnGroundQueryPolyRef{1}<<m_polyBits)-1;
		return static_cast<unsigned int>(ref & polyMask);
#endif
	}

	/// @}
	
private:
	/// Returns pointer to tile in the tile array.
	rgnGroundQueryMeshTile* getTile(int i);
	rgnGroundQueryStatus getMutableTileAndPolyByRef(
		rgnGroundQueryPolyRef ref, rgnGroundQueryMeshTile** tile, rgnGroundQueryPoly** poly);

	/// Returns neighbour tile based on side.
	int getTilesAt(int x, int y,
				   rgnGroundQueryMeshTile** tiles, int maxTiles) const;

	/// Returns neighbour tile based on side.
	int getNeighbourTilesAt(int x, int y, int side,
							rgnGroundQueryMeshTile** tiles, int maxTiles) const;
	
	/// Returns all polygons in neighbour tile based on portal defined by the segment.
	int findConnectingPolys(const float* va, const float* vb,
							const rgnGroundQueryMeshTile* tile, int side,
							rgnGroundQueryPolyRef* con, float* conarea, int maxcon) const;
	
	/// Builds internal polygons links for a tile.
	void connectIntLinks(rgnGroundQueryMeshTile* tile) const;
	/// Builds internal polygons links for a tile.
	void baseOffMeshLinks(rgnGroundQueryMeshTile* tile);

	/// Builds external polygon links for a tile.
	void connectExtLinks(rgnGroundQueryMeshTile* tile, rgnGroundQueryMeshTile* target, int side);
	/// Builds external polygon links for a tile.
	void connectExtOffMeshLinks(rgnGroundQueryMeshTile* tile, rgnGroundQueryMeshTile* target, int side);
	
	/// Removes external links at specified side.
	void unconnectLinks(rgnGroundQueryMeshTile* tile, rgnGroundQueryMeshTile* target) const;
	

	// Private bootstrap queries used while off-mesh connections are being attached. The shared
	// tile visitor keeps their spatial traversal identical to public query traversal.
	
	/// Queries polygons within a tile.
	int queryPolygonsInTile(const rgnGroundQueryMeshTile* tile, const float* qmin, const float* qmax,
							rgnGroundQueryPolyRef* polys, int maxPolys) const;
	/// Find nearest polygon within a tile.
	rgnGroundQueryPolyRef findNearestPolyInTile(const rgnGroundQueryMeshTile* tile, const float* center,
									const float* halfExtents, float* nearestPt) const;
	/// Returns whether position is over the poly and the height at the position if so.
	bool getPolyHeight(const rgnGroundQueryMeshTile* tile, const rgnGroundQueryPoly* poly, const float* pos, float* height) const;
	/// Returns closest point on polygon.
	void closestPointOnPoly(rgnGroundQueryPolyRef ref, const float* pos, float* closest, bool* posOverPoly) const;
	
	rgnGroundQueryNavMeshParams m_params;			///< Canonical initialization parameters.
	int m_tileLutSize;					///< Tile hash lookup size (must be pot).
	int m_tileLutMask;					///< Tile hash lookup mask.

	rgnGroundQueryMeshTile** m_posLookup;			///< Tile hash lookup.
	rgnGroundQueryMeshTile* m_nextFree;				///< Freelist of tiles.
	rgnGroundQueryMeshTile* m_tiles;				///< List of tiles.
		
#ifndef RGN_GROUND_QUERY_POLYREF64
	unsigned int m_saltBits;			///< Number of salt bits in the tile ID.
	unsigned int m_tileBits;			///< Number of tile bits in the tile ID.
	unsigned int m_polyBits;			///< Number of poly bits in the tile ID.
#endif

	friend class rgnGroundQueryNavMeshQuery;
};

/// Allocates a navigation mesh object using the RGN Ground Query allocator.
/// @return A navigation mesh that is ready for initialization, or null on failure.
///  @ingroup rgn_ground_query
rgnGroundQueryNavMesh* rgnGroundQueryAllocNavMesh();

/// Frees the specified navigation mesh object using the RGN Ground Query allocator.
///  @param[in]	navmesh		A navigation mesh allocated using #rgnGroundQueryAllocNavMesh
///  @ingroup rgn_ground_query
void rgnGroundQueryFreeNavMesh(rgnGroundQueryNavMesh* navmesh);

#endif // RGN_GROUND_QUERY_MESH_H

///////////////////////////////////////////////////////////////////////////

// This section contains detailed documentation for members that don't have
// a source file. It reduces clutter in the main section of the header.

/**

@typedef rgnGroundQueryPolyRef
@par

Polygon references are subject to the same invalidate/preserve/restore 
rules that apply to #rgnGroundQueryTileRef's.  If the #rgnGroundQueryTileRef for the polygon's
tile changes, the polygon reference becomes invalid.

Changing a polygon's flags, area id, etc. does not impact its polygon
reference.

@typedef rgnGroundQueryTileRef
@par

The following changes will invalidate a tile reference:

- The referenced tile has been removed from the navigation mesh.
- The navigation mesh has been initialized using a different set
  of #rgnGroundQueryNavMeshParams.

A tile reference is preserved/restored if the tile is added to a navigation 
mesh initialized with the original #rgnGroundQueryNavMeshParams and is added at the
original reference location. (E.g. The lastRef parameter is used with
rgnGroundQueryNavMesh::addTile.)

Basically, if the storage structure of a tile changes, its associated
tile reference changes.


@var unsigned short rgnGroundQueryPoly::neis[RGN_GROUND_QUERY_VERTS_PER_POLYGON]
@par

Each entry represents data for the edge starting at the vertex of the same index. 
E.g. The entry at index n represents the edge data for vertex[n] to vertex[n+1].

A value of zero indicates the edge has no polygon connection. (It makes up the 
border of the navigation mesh.)

The information can be extracted as follows: 
@code 
neighborRef = neis[n] & 0xff; // Get the neighbor polygon reference.

if (neis[n] & #RGN_GROUND_QUERY_EX_LINK)
{
    // The edge is an external (portal) edge.
}
@endcode

@var float rgnGroundQueryMeshHeader::bvQuantFactor
@par

This value is used for converting between world and bounding volume coordinates.
For example:
@code
const float cs = 1.0f / tile->header->bvQuantFactor;
const rgnGroundQueryBVNode* n = &tile->bvTree[i];
if (n->i >= 0)
{
    // This is a leaf node.
    float worldMinX = tile->header->bmin[0] + n->bmin[0]*cs;
    float worldMinY = tile->header->bmin[0] + n->bmin[1]*cs;
    // Etc...
}
@endcode

@struct rgnGroundQueryMeshTile
@par

Tiles generally only exist within the context of a rgnGroundQueryNavMesh object.

Some tile content is optional.  For example, a tile may not contain any
off-mesh connections.  In this case the associated pointer will be null.

If a detail mesh exists it will share vertices with the base polygon mesh.  
Only the vertices unique to the detail mesh will be stored in #detailVerts.

@warning Tiles returned by a rgnGroundQueryNavMesh object are not guarenteed to be populated.
For example: The tile at a location might not have been loaded yet, or may have been removed.
In this case, pointers will be null.  So if in doubt, check the polygon count in the 
tile's header to determine if a tile has polygons defined.

@var float rgnGroundQueryOffMeshConnection::pos[6]
@par

For a properly built navigation mesh, vertex A will always be within the bounds of the mesh. 
Vertex B is not required to be within the bounds of the mesh.

*/
