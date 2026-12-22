    // Keep the expensive part of the ray scene in the local coordinates of
    // the armour. Only the small instance table changes between shutter taps.
    // In a close-up this lets a pauldron block a brazier and the visor peak
    // occlude a reflection, even when the light source is outside the frame.
    using Accel=id<MTLAccelerationStructure>;
    bool portraitRays=false;
    bool coastalRays=false;
    Pipeline rayPipe=nil;
    Accel suitScene=nil;
    std::map<int,Accel> components;
    NSMutableArray<id<MTLAccelerationStructure>> *visibleParts=nil;
    Accel makeAcceleration(Cmd cmd,MTLAccelerationStructureDescriptor* d){
        auto n=[device accelerationStructureSizesWithDescriptor:d];
        auto result=[device newAccelerationStructureWithSize:n.accelerationStructureSize];
        auto temp=[device newBufferWithLength:std::max<NSUInteger>(16,n.buildScratchBufferSize) options:MTLResourceStorageModePrivate];
        auto e=[cmd accelerationStructureCommandEncoder];
        [e buildAccelerationStructure:result descriptor:d scratchBuffer:temp scratchBufferOffset:0];
        [e endEncoding];
        return result;
    }
    Accel localPart(Cmd cmd,int index,int grip){
        int key=index*10+grip;
        if(components.count(key))return components[key];
        auto triangles=[MTLAccelerationStructureTriangleGeometryDescriptor descriptor];
        const auto& m=geo[index];
        triangles.vertexBuffer=m.buffer;
        triangles.vertexBufferOffset=sizeof(Vertex)*m.count*grip;
        triangles.vertexStride=sizeof(Vertex);
        triangles.triangleCount=m.count/3;
        triangles.opaque=YES;
        auto desc=[MTLPrimitiveAccelerationStructureDescriptor descriptor];
        desc.geometryDescriptors=@[triangles];
        return components[key]=makeAcceleration(cmd,desc);
    }
    // Use the same inertial poses for primary rays, shadows and reflected
    // light. Never put an intact copy of a split hull in a ray query.
    bool orbitalRays=false;
    static int intactEnd(int id,const Object& o){
        // The tumbling bow and stern of Lucky cast separate shadows.
        // The undamaged envelope may be reused only beyond the torn decks.
        return (id==MARATHON||id==OUTFIT)&&o.hit.w>0&&std::abs(o.path.w)>.5f
          && length_squared(o.hit.xyz-Daylight::cut)<.0001f?(o.path.w<0?1:2):0;
    }
    static bool orbitalObject(int id,const Object& o){
        if(intactEnd(id,o))return true;
        switch(id){
            case CAIRO:case KET:case SYFON:case MARATHON:case STALWART:
            case OUTFIT:case LONGSWORD:case BOARDER:case SERAPH:case MALTA:
            case GOALKEEPER:case CRADLE:case BARREL:case CLASP:case SALLY:case TRANSFER_WELL:
            case SPINDLE:case COLLAR:case LOCKER:case AIRLOCK:case LDOOR:
            case RDOOR:case STING:case BELLOWS:case BELLOWS_FLAT:case BELLOWS_PORT:
                return o.hit.w<=0&&std::abs(o.path.w)<.5f&&
                     !(id==SYFON&&(o.seams[0].w>0||o.state.w==-714));
            default:return false;
        }
    }
    struct Rigid {int key;V pivot;int slot;};
    std::map<int, vector<Rigid>> hullShapes;
    const vector<Rigid>& hullGeometry(Cmd cmd,int mesh,bool launcher,int end){
        const int group=mesh*6+int(launcher)+2*end;
        auto [shelf, fresh]=hullShapes.try_emplace(group);
        auto &parts=shelf->second;
        if(!fresh)return parts;
        const auto& m=geo[mesh];
        const Vertex* vertices=(const Vertex*)m.buffer.contents;
        // A stencil has no thickness. Keep the steel underneath in the
        // acceleration structure. Separate the moving parts at their hinges.
        std::map<int,vector<uint32_t>> indices;
        for(int i=0;i<m.count;i+=3){
            int material=int(vertices[i].attrib.z);
            if((material>=STENCIL&&material<=GLYPH)||material==EAGLE||material==ROUNDEL||material==TRANSFERS)continue;
            if(end){
                bool keep=true;
                for(int j=0;j<3;j++){
                    V p=vertices[i+j].p-Daylight::cut;
                    if((p.x+p.z*.12f)*(end==1?-1.f:1.f)<156.f){keep=false;break;}
                }
                if(!keep)continue;
            }
            int slot=launcher&&material>=1000?(material-1000)/100:-1;
            auto& ids=indices[slot];
            ids.insert(ids.end(),{uint32_t(i),uint32_t(i+1),uint32_t(i+2)});
        }
        for(const auto &[slot,ids]:indices){
            int key=10000+group*64+(slot+1);
            assert(slot<63&&components.count(key)==0);
            auto tri=[MTLAccelerationStructureTriangleGeometryDescriptor descriptor];
            tri.vertexBuffer=m.buffer;
            tri.vertexStride=sizeof(Vertex);
            tri.indexType=MTLIndexTypeUInt32;
            tri.indexBuffer=[device newBufferWithBytes:ids.data() length:ids.size()*sizeof(uint32_t) options:MTLResourceStorageModeShared];
            tri.triangleCount=ids.size()/3;
            tri.opaque=YES;
            auto d=[MTLPrimitiveAccelerationStructureDescriptor descriptor];
            d.geometryDescriptors=@[tri];
            components[key]=makeAcceleration(cmd,d);
            auto p=vertices[ids.front()].attrib;
            parts.push_back({key,v(0,p.x,p.y),slot});
        }
        return parts;
    }
    void assembleSuit(Cmd cmd,const Stage& a){
        using Instance=MTLAccelerationStructureInstanceDescriptor;
        suitScene=nil;
        if(!portraitRays)return;
        // At sea level, retain offscreen city blocks and flight elements.
        // They can still block the sun or appear in the water and glass.
        coastalRays=a.atm>2.f&&!getenv("NO_COAST_SHADOWS");
        orbitalRays=a.atm==0&&!getenv("NO_ORBIT_SHADOWS");
        bool visible=coastalRays||orbitalRays;
        for(const auto& p:a.placements)
            if(p.mesh/3==MK_HELM&&length_squared(p.obj.origin.xyz-a.eye)<48.f*48.f){visible=true;break;}
        if(!visible)return;
        auto pack=[](V p){return MTLPackedFloat3Make(p.x,p.y,p.z);};
        visibleParts=[NSMutableArray array];
        vector<Instance> bodies;
        std::map<int,uint32_t> refs;
        auto insert=[&](int key,Accel part,Basis axes,V p,uint32_t mask){
            Instance d={};
            d.transformationMatrix=MTLPackedFloat4x3(pack(axes.x),pack(axes.y),pack(axes.z),pack(p));
            d.mask=mask;
            d.options=MTLAccelerationStructureInstanceOptionOpaque;
            auto [id,fresh]=refs.try_emplace(key,(uint32_t)visibleParts.count);
            if(fresh)[visibleParts addObject:part];
            d.accelerationStructureIndex=id->second;
            bodies.push_back(d);
        };
        for(const auto& p:a.placements){
            int id=p.mesh/3;
            bool bridge=id==STALWART&&p.obj.state.w==142.f&&length_squared(p.obj.origin.xyz-a.eye)<36100.f;
            if(!geo[p.mesh].count)continue;
            const auto& o=p.obj;
            Basis b={o.x.xyz,o.y.xyz,o.z.xyz};
            if(orbitalRays&&orbitalObject(id,o)){
                bool active=(id==MARATHON||id==STALWART)&&o.z.w!=0;
                int end=intactEnd(id,o);
                uint32_t mask=8u|((id==AIRLOCK||id==LDOOR||id==RDOOR)?16u:end?32u:0u);
                for(auto& part:hullGeometry(cmd,p.mesh,active,end)){
                    int slot=part.slot;
                    if(slot>=0&&o.lids[slot]){
                        Basis rot=rx(-1.602f*(float(o.lids[slot])/65535.f));
                        insert(part.key,components[part.key],b*rot,o.origin.xyz+b*(part.pivot-rot*part.pivot),mask);
                    }else insert(part.key,components[part.key],b,o.origin.xyz,mask);
                }
                if(!bridge)continue;
            }
            if(coastalRays){
                if(id<TIDAL&&id!=PELICAN&&id!=SYFON)continue;
                if(id==TIDAL)continue;
                // A bending freight container is rasterized from deformed
                // vertices. It must not also cast its undeformed silhouette.
                if(id==LORRY_BODY&&p.obj.state.x>0)continue;
            }else if(!(id>=MK_HELM&&id<=MK_BOOT)&&id!=BOMB&&id!=MK_NECK&&!bridge)continue;

            int grip=id==MK_HAND?int(sat(o.y.w)*8.f+.5f):0;
            insert(p.mesh*10+grip,localPart(cmd,p.mesh,grip),b,o.origin.xyz,coastalRays?4u:(id==BOMB||bridge)?2u:1u);
        }
        if(bodies.empty())return;
        auto desc=[MTLInstanceAccelerationStructureDescriptor descriptor];
        desc.instancedAccelerationStructures=visibleParts;
        desc.instanceCount=bodies.size();
        desc.instanceDescriptorBuffer=[device newBufferWithBytes:bodies.data() length:sizeof(Instance)*bodies.size() options:MTLResourceStorageModeShared];
        desc.instanceDescriptorStride=sizeof(Instance);
        suitScene=makeAcceleration(cmd,desc);
    }
