#pragma once
// Reading and rewriting Crimson Desert skinned meshes (.pac) for the Venus outfit refit.
// Ported from CrimsonForge's PAC parser and importer (MIT, see licenses) and Hex Appeal's
// development refit tool. Only vertex positions, normals and tangents are rewritten; skinning,
// UVs, indices and every other byte are kept.
#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace hex::pac {
using Vec3=std::array<double,3>;
using Face=std::array<uint32_t,3>;

struct Descriptor {
    std::array<float,3> boundsMin{},boundsExtent{};
    std::vector<uint32_t> vertexCounts,indexCounts;
    size_t offset=0;   // absolute offset of the descriptor in the decompressed data
};
struct Layout {int lod=0,descriptor=0;uint32_t vertices=0,indices=0;size_t vertexOffset=0,indexOffset=0;int stride=40;};
struct Mesh {
    std::string data;   // decompressed PAR
    std::vector<Descriptor> descriptors;
    std::vector<Layout> layouts;
};
struct Part {std::vector<Vec3> points;std::vector<Face> faces;};

// Decompresses a PAR container's LZ4 sections and recovers its descriptors and LOD layouts.
bool read(std::string_view file,Mesh& mesh,std::string& error);
// Positions of one layout.
std::vector<Vec3> positions(const Mesh& mesh,const Layout& layout);
std::vector<Face> faces(const Mesh& mesh,const Layout& layout);
// All LOD0 layouts joined into one point/face set.
Part lod0(const Mesh& mesh);
// LOD0 per descriptor (submeshes), used for bodies.
std::vector<Part> lod0Parts(const Mesh& mesh);

struct WriteStats {size_t changedVertices=0,stabilised=0;double maxMove=0,maxError=0;};
// Moves every vertex of every LOD through 'field', keeps triangles from folding, recomputes
// normals and tangents, rewrites descriptor bounds and checks the result reads back the same.
bool rewrite(const Mesh& mesh,const std::function<void(std::vector<Vec3>&)>& field,std::string& out,WriteStats& stats,std::string& error);
}
