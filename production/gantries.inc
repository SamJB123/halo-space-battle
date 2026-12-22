// Keep each ventral transfer bay with its parent through the entire
// orbit, including when it becomes scrap. The hangar doors are in the
// carrier frame, the ejectors are in rack coordinates.
inline void gantries(Battle& a,Unit unit,float t){
    auto count=a.placements.size();
    for(size_t m=0;m<count;m++){
        int id=a.placements[m].mesh/3;
        bool wreck=id>=RELIC&&id<RELIC+10;
        if(id!=SYFON&&!wreck)continue;
        auto& o=a.placements[m].obj;
        Pose parent={o.origin.xyz,{o.x.xyz,o.y.xyz,o.z.xyz}};
        bool lead=a.placements[m].registry==Cast::Penance||unit==COAST;
        bool launch=unit==ASSAULT_WAVE;
        Basis g=parent.b*ry(-PI);
        for(int j=0;j<6;j++){
            V port=parent*dock(j);
            if(!wreck||Riven::which(outerCradle(j))==id-RELIC)
                a.obj(SALLY,{parent*outerCradle(j),parent.b*TransferBay::axes(j)},{0,1,0,-1},{},{},true,1);
            if(wreck&&Riven::which(dock(j))!=id-RELIC)continue;
            int style=TransferBay::dogleg(j)?2:(lead?0:1);
            // Only the first straight shaft is ever seen at this range.
            // Its mouth and all four moving jaws change resolution with
            // the cut, in the same coordinates and on the same clock.
            bool close=launch&&lead&&j==0&&t<127.76f;
            a.obj(close?TRANSFER_WELL:SALLY,{port,parent.b*TransferBay::axes(j)},{0,1,0,-1},{},{},true,style);
            if(!lead)continue;
            // Reserve the inboard bay for three consecutive boarding
            // parties. The two auxiliary rows use the outer cradles.
            float open=0;
            if(launch)for(int turn=0;turn<3;turn++){
                float age=t-embark(j+6*turn);
                open+=s(age,-.54,-.041)*s(age,.72,.391);
            }
            for(float k:{-1.f,1.f})for(float x:{-12.f,12.f}){
                V pivot=port+g*v(x,-23,k*(x>0?40.74:41.84));
                Basis b=g*ry(k*PI*.5)*rz(-.943*open);
                a.obj(CLASP,{pivot,b},{0,1,0,-1},{},{},true,close?1:0);
                a.obj(COLLAR,{pivot+g.y*6,g*rz(PI*.5)*rx(PI*.5)},{0,1,0,-1},{},{},true,2);
            }
            if(!launch)continue;
            float on=s(t,124.88,125.01)*s(t,131.04,130.52);
            float f=bell(t,embark(j),.36)+bell(t,embark(j+6),.36)+bell(t,embark(j+12),.36);
            a.glow(port-g.y*14,72,ARC*((.016+.047*open)*on));
            a.glow(port-g.y*5,102,LILAC*((.031+f*.064)*on));
            a.light(port-g.y*27,LILAC*((.137+.377*f)*on),69);
        }
    }
}
