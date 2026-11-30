#pragma once
// Geometry for the Venus outfit refit: nearest-neighbour search, signed distance to a body,
// the smoothed body-difference field and clipping corrections. Mirrors Hex Appeal's
// development refit tool (numpy/scipy) so both give the same fits.
#include "pac_mesh.h"
#include <vector>

namespace hex::refit {
using pac::Vec3;
using pac::Face;

class KdTree {
public:
    KdTree()=default;
    explicit KdTree(std::vector<Vec3> points);
    // k nearest points, nearest first.
    void query(const Vec3& p,size_t k,std::vector<size_t>& index,std::vector<double>& distance) const;
    size_t size() const{return points.size();}
private:
    struct Node {double split=0;int axis=-1;size_t begin=0,end=0,left=0,right=0;};
    std::vector<Vec3> points;std::vector<size_t> order;std::vector<Node> nodes;
    size_t build(size_t begin,size_t end,int depth);
};
class Surface {
public:
    Surface(const std::vector<Vec3>& points,const std::vector<Face>& faces);
    // Signed distance (positive along the face normal) and that normal, per point.
    void query(const std::vector<Vec3>& points,std::vector<double>& distance,std::vector<Vec3>& normal) const;
    std::vector<double> distance(const std::vector<Vec3>& points) const;
private:
    std::vector<std::array<Vec3,3>> triangles;std::vector<Vec3> normals;KdTree centres;
};
struct BodyMesh {std::vector<pac::Part> parts;std::vector<Vec3> points;std::vector<Face> faces;};
BodyMesh bodyMesh(std::vector<pac::Part> parts);
bool sameTopology(const BodyMesh& a,const BodyMesh& b);
// Smoothed field moving points from the source body's shape to the target's (first submesh, the head, held still).
class BodyField {
public:
    BodyField(const BodyMesh& source,const BodyMesh& target,double range);
    void apply(std::vector<Vec3>& points) const;
private:
    static constexpr double step=0.02;
    Vec3 low{-0.65,-0.20,-0.65};size_t n[3]{};std::vector<double> values[3];
    double sample(int component,double x,double y,double z) const;
};
// Corrections: push points out to 'required', optionally pull snug areas in, then spread smoothly.
struct CorrectionReport {size_t pushed=0,tightened=0;double maxPushMm=0,maxTightenMm=0;};
std::vector<Vec3> corrections(const std::vector<Vec3>& points,const std::vector<Face>& faces,const Surface& surface,
                              const std::vector<double>& required,double gap,bool tighten,double tightenMax,CorrectionReport& report);
// Carries LOD0 corrections to every LOD: inverse-distance blend of the 4 nearest, faded out over 2 cm.
class CorrectionField {
public:
    CorrectionField(std::vector<Vec3> base,std::vector<Vec3> vectors);
    void apply(std::vector<Vec3>& points) const;
private:
    KdTree tree;std::vector<Vec3> vectors;
};
double median(std::vector<double> values);
double spread(const std::vector<double>& values);   // median absolute deviation
struct FitSummary {size_t clipping=0,near=0;double deepestMm=0,medianGapMm=0;};
FitSummary summary(const std::vector<double>& distance,const std::vector<double>& required);
}
