#pragma once
#include "mesh.hpp"
// CPU triangle checks against exactly the same meshes the renderer sees.
namespace Sight {
struct Bounds{
    V lo=W*1.e30f,hi=W*-1.e30f;
    void include(V p){lo=simd::min(lo,p);hi=simd::max(hi,p);}
    bool ray(V p,V d,float end)const{
        float start=0;
        for(int k=0;k<3;k++){
            if(fabsf(d[k])<.000001f){
                if(p[k]<lo[k]||p[k]>hi[k])return false;
            }else{
                float a=(lo[k]-p[k])/d[k],b=(hi[k]-p[k])/d[k];
                if(a>b)std::swap(a,b);
                start=std::max(start,a);end=std::min(end,b);
                if(end<start)return false;
            }
        }
        return true;
    }
};
struct Node{
    Bounds box;
    int begin,end,left=-1,right=-1;
};
struct Query{
    const vector<Vertex> &mesh;
    vector<Node> tree;
    vector<int> indices;
    V center(int i)const{return (mesh[i].p+mesh[i+1].p+mesh[i+2].p)/3;}
    int split(int start,int end){
        int index=tree.size();
        tree.emplace_back();
        Node node{Bounds{},start,end};
        Bounds means;
        for(int i=start;i<end;i++){
            int at=indices[i];
            for(int k=0;k<3;k++)node.box.include(mesh[at+k].p);
            means.include(center(at));
        }
        if(end-start>8){
            V extent=means.hi-means.lo;
            int k=extent.x>extent.y?0:1;
            if(extent.z>extent[k])k=2;
            int mid=(start+end)/2;
            std::nth_element(indices.begin()+start,indices.begin()+mid,indices.begin()+end,
                [&](int a,int b){return center(a)[k]<center(b)[k];});
            node.left=split(start,mid);
            node.right=split(mid,end);
        }
        tree[index]=node;
        return index;
    }
    Query(const Mesh &m):mesh(m.verts){
        for(int i=0;i<mesh.size();i+=3)indices.push_back(i);
        split(0,indices.size());
    }
    int first(V p,V d,float &end,int node=0)const{
        auto n=tree[node];
        if(!n.box.ray(p,d,end))return -1;
        if(n.left!=-1){
            int a=first(p,d,end,n.left),b=first(p,d,end,n.right);
            return b>=0?b:a;
        }
        int hit=-1;
        for(int i=n.begin;i<n.end;i++){
            int at=indices[i];
            V a=mesh[at].p,b=mesh[at+1].p-a,c=mesh[at+2].p-a;
            V h=cross(d,c);
            float det=dot(b,h);
            if(fabsf(det)<1.e-8)continue;
            V s=p-a;
            float u=dot(s,h)/det;if(u<0||u>1)continue;
            V q=cross(s,b);
            float v=dot(d,q)/det;if(v<0||u+v>1)continue;
            float t=dot(c,q)/det;
            if(t>=0&&t<end){hit=at;end=t;}
        }
        return hit;
    }
    int contacts(const Mesh& m,Pose offset,V &firstPoint)const{
        int count=0;
        for(int i=0;i<m.verts.size();i+=3){
            V p[3];
            for(int j=0;j<3;j++)p[j]=offset*m.verts[i+j].p;
            for(int j=0;j<3;j++){
                float end=1;
                V d=p[(j+1)%3]-p[j];
                if(first(p[j],d,end)!=-1){
                    if(!count)firstPoint=p[j]+d*end;
                    count++;break;
                }
            }
        }
        return count;
    }
};
}
