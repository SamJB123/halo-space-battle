#pragma once
#include "stage.hpp"
// Measurements in metres, all joints in the wearer's anatomical frame.
// +X is forward, +Y is up, +Z is the right side. The helmet, harness and
// reactor pack follow the Mark VI in the two supplied Cairo cinematics.
namespace MarkVI {
struct Armor:Mesh{
    using Mesh::Mesh;
    // Plate sections are horizontal in the chest and limbs, with width
    // along Z. A distinct lip catches the light on the thick titanium edges.
    void shell(std::initializer_list<Sect> sections,int mat=OLIVE,float tint=1){
        group({O,rz(PI*.5)},[&]{beam(sections,mat,tint);});
    }
    void fastener(V center,V d,float radius=.0061f){
        if(lod)return;
        rod(center-d*radius*.72,center+d*radius*.18,radius*1.24,UNDERSUIT,10);
        rod(center,center+d*radius*.24,radius*.77,TITANIUM,6);
    }
    #include "metalwork.inc"
    #include "markvi_head.inc"
    #include "harness.inc"
    #include "suit_limb.inc"
    void build(int id){
        if(id==MK_NECK)gaiter();
        if(id==MK_HELM)helmet();
        if(id==MK_BODY)chest();
        if(id==MK_HIP)belt();
        if(id==MK_BICEPS)bicep();
        if(id==MK_ELBOW)forearm();
        if(id==MK_HAND||id==MK_OPEN)hand(id==MK_OPEN);
        if(id==MK_THIGH)thigh();
        if(id==MK_SHIN)greave();
        if(id==MK_BOOT)boot();
    }
};
}
