#include "refit_geometry.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <queue>
#include <set>

namespace hex::refit {
namespace {
Vec3 sub(const Vec3& a,const Vec3& b){return {a[0]-b[0],a[1]-b[1],a[2]-b[2]};}
Vec3 add(const Vec3& a,const Vec3& b){return {a[0]+b[0],a[1]+b[1],a[2]+b[2]};}
Vec3 mul(const Vec3& a,double s){return {a[0]*s,a[1]*s,a[2]*s};}
double dot(const Vec3& a,const Vec3& b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
Vec3 cross(const Vec3& a,const Vec3& b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
double length(const Vec3& a){return std::sqrt(dot(a,a));}
double squared(const Vec3& a,const Vec3& b){const auto d=sub(a,b);return dot(d,d);}
std::vector<std::vector<size_t>> neighbours(size_t count,const std::vector<Face>& faces){
    std::vector<std::set<size_t>> sets(count);
    for(const auto& f:faces){
        if(f[0]>=count||f[1]>=count||f[2]>=count)continue;
        sets[f[0]].insert({size_t(f[1]),size_t(f[2])});sets[f[1]].insert({size_t(f[0]),size_t(f[2])});sets[f[2]].insert({size_t(f[0]),size_t(f[1])});
    }
    std::vector<std::vector<size_t>> out(count);
    for(size_t i=0;i<count;++i)out[i].assign(sets[i].begin(),sets[i].end());
    return out;
}
std::vector<Vec3> smooth(std::vector<Vec3> v,const std::vector<std::vector<size_t>>& nb,int passes){
    for(int pass=0;pass<passes;++pass){
        std::vector<Vec3> next(v.size());
        for(size_t i=0;i<v.size();++i){
            if(nb[i].empty()){next[i]=v[i];continue;}
            Vec3 mean{0,0,0};for(const auto j:nb[i])mean=add(mean,v[j]);
            mean=mul(mean,1.0/double(nb[i].size()));
            next[i]=mul(add(v[i],mean),0.5);
        }
        v=std::move(next);
    }
    return v;
}
std::vector<Vec3> vertexNormals(const std::vector<Vec3>& p,const std::vector<Face>& faces){
    std::vector<Vec3> n(p.size(),Vec3{0,0,0});
    for(const auto& f:faces){
        if(f[0]>=p.size()||f[1]>=p.size()||f[2]>=p.size())continue;
        const auto fn=cross(sub(p[f[1]],p[f[0]]),sub(p[f[2]],p[f[0]]));
        for(const auto i:f)n[i]=add(n[i],fn);
    }
    for(auto& x:n)x=mul(x,1.0/std::max(length(x),1e-15));
    return n;
}
// scipy.ndimage.gaussian_filter1d with mode 'reflect' and truncate 4.
void gaussian(std::vector<double>& v,const size_t n[3],int axis,double sigma){
    const int radius=int(4.0*sigma+0.5);
    std::vector<double> weight(size_t(2*radius+1));
    double total=0;for(int i=-radius;i<=radius;++i){weight[size_t(i+radius)]=std::exp(-0.5*double(i*i)/(sigma*sigma));total+=weight[size_t(i+radius)];}
    for(auto& w:weight)w/=total;
    const size_t stride[3]={n[1]*n[2],n[2],1};
    const size_t len=n[axis];
    std::vector<double> line(len),out(len);
    const int a=(axis+1)%3,b=(axis+2)%3;
    for(size_t i=0;i<n[a];++i)for(size_t j=0;j<n[b];++j){
        const size_t base=i*stride[a]+j*stride[b];
        for(size_t k=0;k<len;++k)line[k]=v[base+k*stride[axis]];
        for(size_t k=0;k<len;++k){
            double sum=0;
            for(int o=-radius;o<=radius;++o){
                long long at=(long long)k+o;
                if(at<0)at=-at-1;else if(at>=(long long)len)at=2*(long long)len-at-1;
                at=std::clamp<long long>(at,0,(long long)len-1);
                sum+=weight[size_t(o+radius)]*line[size_t(at)];
            }
            out[k]=sum;
        }
        for(size_t k=0;k<len;++k)v[base+k*stride[axis]]=out[k];
    }
}
}

KdTree::KdTree(std::vector<Vec3> p):points(std::move(p)){
    order.resize(points.size());std::iota(order.begin(),order.end(),size_t(0));
    if(!points.empty()){nodes.reserve(points.size()/4+8);build(0,points.size(),0);}
}
size_t KdTree::build(size_t begin,size_t end,int){
    const size_t id=nodes.size();nodes.push_back({});
    nodes[id].begin=begin;nodes[id].end=end;
    if(end-begin<=8)return id;
    Vec3 lo{1e300,1e300,1e300},hi{-1e300,-1e300,-1e300};
    for(size_t i=begin;i<end;++i)for(int k=0;k<3;++k){lo[k]=std::min(lo[k],points[order[i]][k]);hi[k]=std::max(hi[k],points[order[i]][k]);}
    int axis=0;for(int k=1;k<3;++k)if(hi[k]-lo[k]>hi[axis]-lo[axis])axis=k;
    const size_t mid=(begin+end)/2;
    std::nth_element(order.begin()+begin,order.begin()+mid,order.begin()+end,[&](size_t x,size_t y){return points[x][axis]<points[y][axis];});
    const double split=points[order[mid]][axis];
    const size_t left=build(begin,mid,0),right=build(mid,end,0);
    nodes[id].axis=axis;nodes[id].split=split;nodes[id].left=left;nodes[id].right=right;
    return id;
}
void KdTree::query(const Vec3& p,size_t k,std::vector<size_t>& index,std::vector<double>& distance) const{
    index.clear();distance.clear();
    if(points.empty()||!k)return;
    k=std::min(k,points.size());
    std::priority_queue<std::pair<double,size_t>> heap;
    // Depth-first with the nearer child first; a far child is visited only if it can still help.
    struct Item {size_t node;double bound;};
    std::vector<Item> work{{0,0.0}};
    while(!work.empty()){
        const auto item=work.back();work.pop_back();
        if(heap.size()==k&&item.bound>heap.top().first)continue;
        const auto& node=nodes[item.node];
        if(node.axis<0){
            for(size_t i=node.begin;i<node.end;++i){
                const double d=squared(p,points[order[i]]);
                if(heap.size()<k)heap.push({d,order[i]});
                else if(d<heap.top().first){heap.pop();heap.push({d,order[i]});}
            }
            continue;
        }
        const double diff=p[node.axis]-node.split;
        const size_t nearChild=diff<0?node.left:node.right,farChild=diff<0?node.right:node.left;
        work.push_back({farChild,std::max(item.bound,diff*diff)});
        work.push_back({nearChild,item.bound});
    }
    index.resize(heap.size());distance.resize(heap.size());
    for(size_t i=heap.size();i-->0;){distance[i]=std::sqrt(heap.top().first);index[i]=heap.top().second;heap.pop();}
}

Surface::Surface(const std::vector<Vec3>& points,const std::vector<Face>& faces){
    std::vector<Vec3> centre;
    for(const auto& f:faces){
        if(f[0]>=points.size()||f[1]>=points.size()||f[2]>=points.size())continue;
        const std::array<Vec3,3> t{points[f[0]],points[f[1]],points[f[2]]};
        triangles.push_back(t);
        const auto n=cross(sub(t[1],t[0]),sub(t[2],t[0]));
        normals.push_back(mul(n,1.0/std::max(length(n),1e-15)));
        centre.push_back(mul(add(add(t[0],t[1]),t[2]),1.0/3.0));
    }
    centres=KdTree(std::move(centre));
}
void Surface::query(const std::vector<Vec3>& points,std::vector<double>& distance,std::vector<Vec3>& normal) const{
    distance.assign(points.size(),std::numeric_limits<double>::infinity());normal.assign(points.size(),Vec3{0,0,1});
    std::vector<size_t> ids;std::vector<double> ds;
    for(size_t pi=0;pi<points.size();++pi){
        const auto& p=points[pi];
        centres.query(p,48,ids,ds);
        double best=std::numeric_limits<double>::infinity();Vec3 closest{0,0,0};size_t bestTri=0;
        for(const auto ti:ids){
            const auto& t=triangles[ti];const auto& n=normals[ti];
            const auto &a=t[0],&b=t[1],&c=t[2];
            const auto proj=sub(p,mul(n,dot(sub(p,a),n)));
            const auto ab=sub(b,a),ac=sub(c,a),w=sub(proj,a);
            const double d00=dot(ab,ab),d01=dot(ab,ac),d11=dot(ac,ac),d20=dot(w,ab),d21=dot(w,ac);
            const double den=d00*d11-d01*d01;
            const double u=(d11*d20-d01*d21)/std::max(den,1e-20),v=(d00*d21-d01*d20)/std::max(den,1e-20);
            const auto consider=[&](const Vec3& q){const double s=squared(p,q);if(s<best){best=s;closest=q;bestTri=ti;}};
            if(u>=0&&v>=0&&u+v<=1&&den>1e-18)consider(proj);
            const Vec3* ends[3][2]={{&a,&b},{&b,&c},{&c,&a}};
            for(const auto& e:ends){
                const auto edge=sub(*e[1],*e[0]);
                const double f=std::clamp(dot(sub(p,*e[0]),edge)/std::max(dot(edge,edge),1e-20),0.0,1.0);
                consider(add(*e[0],mul(edge,f)));
            }
        }
        if(!ids.empty()){distance[pi]=dot(sub(p,closest),normals[bestTri]);normal[pi]=normals[bestTri];}
    }
}
std::vector<double> Surface::distance(const std::vector<Vec3>& points) const{
    std::vector<double> d;std::vector<Vec3> n;query(points,d,n);return d;
}

BodyMesh bodyMesh(std::vector<pac::Part> parts){
    BodyMesh body;body.parts=std::move(parts);
    for(const auto& part:body.parts){
        const auto base=uint32_t(body.points.size());
        body.points.insert(body.points.end(),part.points.begin(),part.points.end());
        for(auto f:part.faces){for(auto& i:f)i+=base;body.faces.push_back(f);}
    }
    return body;
}
bool sameTopology(const BodyMesh& a,const BodyMesh& b){
    if(a.parts.size()!=b.parts.size())return false;
    for(size_t i=0;i<a.parts.size();++i)
        if(a.parts[i].points.size()!=b.parts[i].points.size()||a.parts[i].faces!=b.parts[i].faces)return false;
    return true;
}

BodyField::BodyField(const BodyMesh& source,const BodyMesh& target,double range){
    std::vector<Vec3> points,delta;
    for(size_t i=0;i<source.parts.size();++i)
        for(size_t j=0;j<source.parts[i].points.size();++j){
            points.push_back(source.parts[i].points[j]);
            delta.push_back(i?sub(target.parts[i].points[j],source.parts[i].points[j]):Vec3{0,0,0});
        }
    const KdTree tree(points);
    const Vec3 high{0.65,2.10,0.65};
    for(int k=0;k<3;++k)n[k]=size_t(std::ceil((high[k]+step/2-low[k])/step-1e-9));
    const size_t total=n[0]*n[1]*n[2];
    for(auto& v:values)v.assign(total,0.0);
    std::vector<size_t> ids;std::vector<double> ds;
    for(size_t i=0;i<n[0];++i)for(size_t j=0;j<n[1];++j)for(size_t l=0;l<n[2];++l){
        const Vec3 g{low[0]+double(i)*step,low[1]+double(j)*step,low[2]+double(l)*step};
        tree.query(g,12,ids,ds);
        if(ids.empty())continue;
        double sum=0;Vec3 shift{0,0,0};
        std::vector<double> w(ids.size());
        for(size_t q=0;q<ids.size();++q){w[q]=1.0/std::pow(std::max(ds[q],0.001),2);sum+=w[q];}
        for(size_t q=0;q<ids.size();++q)shift=add(shift,mul(delta[ids[q]],w[q]/sum));
        shift=mul(shift,std::exp(-std::pow(ds[0]/range,2)));
        const size_t at=(i*n[1]+j)*n[2]+l;
        for(int c=0;c<3;++c)values[c][at]=shift[c];
    }
    for(int c=0;c<3;++c)for(int axis=0;axis<3;++axis)gaussian(values[c],n,axis,0.8);
}
double BodyField::sample(int c,double x,double y,double z) const{
    const double coord[3]={x,y,z};size_t i0[3];double t[3];
    for(int k=0;k<3;++k){
        const double v=std::clamp(coord[k],0.0,double(n[k]-1));
        i0[k]=std::min(size_t(std::floor(v)),n[k]-2);t[k]=v-double(i0[k]);
    }
    const auto at=[&](size_t a,size_t b,size_t d){return values[c][(a*n[1]+b)*n[2]+d];};
    double result=0;
    for(int dx=0;dx<2;++dx)for(int dy=0;dy<2;++dy)for(int dz=0;dz<2;++dz){
        const double w=(dx?t[0]:1-t[0])*(dy?t[1]:1-t[1])*(dz?t[2]:1-t[2]);
        if(w!=0)result+=w*at(i0[0]+dx,i0[1]+dy,i0[2]+dz);
    }
    return result;
}
void BodyField::apply(std::vector<Vec3>& points) const{
    for(auto& p:points){
        const double x=(p[0]-low[0])/step,y=(p[1]-low[1])/step,z=(p[2]-low[2])/step;
        const Vec3 shift{sample(0,x,y,z),sample(1,x,y,z),sample(2,x,y,z)};
        p=add(p,shift);
    }
}

std::vector<Vec3> corrections(const std::vector<Vec3>& points,const std::vector<Face>& faces,const Surface& surface,
                              const std::vector<double>& required,double gap,bool tighten,double tightenMax,CorrectionReport& report){
    report={};
    std::vector<double> d;std::vector<Vec3> n;surface.query(points,d,n);
    const auto gn=vertexNormals(points,faces);
    const auto nb=neighbours(points.size(),faces);
    std::vector<char> near(points.size());
    for(size_t i=0;i<points.size();++i)near[i]=std::fabs(d[i])<0.05;
    std::vector<double> push(points.size(),0.0),amount(points.size(),0.0);
    for(size_t i=0;i<points.size();++i){
        if(near[i]&&d[i]<required[i])push[i]=required[i]-d[i];
        amount[i]=push[i];
        if(push[i]>0.0005)++report.pushed;
        report.maxPushMm=std::max(report.maxPushMm,push[i]*1000);
    }
    if(tighten){
        std::vector<Vec3> conform(points.size(),Vec3{0,0,0});
        for(size_t i=0;i<points.size();++i)conform[i][0]=near[i]&&dot(gn[i],n[i])>0.6?1.0:0.0;
        conform=smooth(conform,nb,4);
        for(size_t i=0;i<points.size();++i){
            const double excess=d[i]-gap;
            if(conform[i][0]>0.6&&excess>0.003&&d[i]<0.04&&push[i]==0){
                const double pull=-std::min(excess,tightenMax);
                amount[i]+=pull;++report.tightened;report.maxTightenMm=std::max(report.maxTightenMm,-pull*1000);
            }
        }
    }
    std::vector<Vec3> vec(points.size());
    for(size_t i=0;i<points.size();++i)vec[i]=mul(n[i],amount[i]);
    vec=smooth(vec,nb,6);
    // Smoothing must not undo the push.
    for(int pass=0;pass<3;++pass){
        std::vector<Vec3> moved(points.size());
        for(size_t i=0;i<points.size();++i)moved[i]=add(points[i],vec[i]);
        std::vector<double> d2;std::vector<Vec3> n2;surface.query(moved,d2,n2);
        bool any=false;
        for(size_t i=0;i<points.size();++i)
            if(near[i]&&d2[i]<required[i]-0.0002){vec[i]=add(vec[i],mul(n2[i],required[i]-d2[i]));any=true;}
        if(!any)break;
    }
    return vec;
}

CorrectionField::CorrectionField(std::vector<Vec3> base,std::vector<Vec3> v):tree(std::move(base)),vectors(std::move(v)){}
void CorrectionField::apply(std::vector<Vec3>& points) const{
    if(!tree.size())return;
    std::vector<size_t> ids;std::vector<double> ds;
    for(auto& p:points){
        tree.query(p,4,ids,ds);
        double sum=0;std::vector<double> w(ids.size());
        for(size_t q=0;q<ids.size();++q){w[q]=1.0/std::pow(std::max(ds[q],1e-5),2);sum+=w[q];}
        Vec3 shift{0,0,0};
        for(size_t q=0;q<ids.size();++q)shift=add(shift,mul(vectors[ids[q]],w[q]/sum));
        p=add(p,mul(shift,std::clamp(1.0-ds[0]/0.02,0.0,1.0)));
    }
}

double median(std::vector<double> v){
    if(v.empty())return 0;
    const size_t mid=v.size()/2;
    std::nth_element(v.begin(),v.begin()+mid,v.end());
    const double upper=v[mid];
    if(v.size()%2)return upper;
    return (upper+*std::max_element(v.begin(),v.begin()+mid))/2;
}
double spread(const std::vector<double>& v){
    if(v.empty())return std::numeric_limits<double>::infinity();
    const double m=median(v);
    std::vector<double> dev(v.size());
    for(size_t i=0;i<v.size();++i)dev[i]=std::fabs(v[i]-m);
    return median(std::move(dev));
}
FitSummary summary(const std::vector<double>& d,const std::vector<double>& required){
    FitSummary s;std::vector<double> gaps;double deepest=0;bool any=false;
    for(size_t i=0;i<d.size();++i){
        if(!(std::fabs(d[i])<0.04))continue;
        ++s.near;any=true;
        if(d[i]<required[i]-0.001)++s.clipping;
        deepest=std::max(deepest,required[i]-d[i]);
        if(d[i]>0)gaps.push_back(d[i]);
    }
    s.deepestMm=any?std::max(deepest,0.0)*1000:0;
    s.medianGapMm=gaps.empty()?0:median(gaps)*1000;
    return s;
}
}
