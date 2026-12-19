    // A late join may find a non-neutral pose from the *previous* solo frame.
    // Withdraw the verified old image in this tick, even if the new pose was
    // rejected. Never touch a detached resource or a third party's modification.
    void retireSolo(){
        instance::suspend();
        for(unsigned i=0;i<parts.size();++i){
            auto& s=parts[i];auto& p=s.active;sharedUntil[i]=frameTick+350;
            if(p.isolated||!p.vb||p.rows.empty())continue;
            s.changed();
            if(gpu.broken||!valid(i,p))continue;
            try{
                std::vector<CopyOp> neutral;
                for(auto& r:p.rows)if(r.last!=r.mesh->neutral){
                    auto known=r.checkedRead(gpu,p.vb.Get(),[&]{return valid(i,p);});
                    if(known==r.mesh->neutral)continue;
                    check(known==r.last,"changed solo contents");
                    neutral.push_back(r.stage(p.vb.Get(),r.mesh->neutral));
                }
                if(!neutral.empty())gpu.batch(neutral,[&]{return valid(i,p);});
                for(auto& r:p.rows){r.last=r.mesh->neutral;r.evaluated=false;r.clearMirrorPose();}
                forget(p.poseTag);
                ++neutralized;
            }catch(const std::exception& ex){
                if(gpu.broken||valid(i,p))s.failed(GetTickCount64(),ex.what(),i);
            }
        }
    }
    // Every upload has a captured resource epoch. Readbacks run in a separate wave.
    // If a part disappears before Execute, discard it and re-record other valid rows.
    bool submitWave(PeerCopies& batch,bool audit){
        if(batch.empty())return false;
        for(unsigned attempt=0;attempt<2;++attempt){
            bool stale=false,withdraw=false;
            try{
                copies.clear();copies.reserve(batch.size());
                for(auto& t:batch)copies.push_back(t.op);
                const auto start=Clock::now();
                gpu.batch(copies,[&]{
#ifdef SKS_INJECT_TEST
                    if(!audit&&atCommit){auto fn=std::move(atCommit);atCommit={};fn();}
#endif
                    if(!queueCurrent())return false;
                    Slot* previous=nullptr;bool direct=false;
                    for(auto& t:batch){
                        auto& s=t.slot();auto& p=s.active;
                        if(&s==previous)continue;
                        previous=&s;
                        bool ok=s.ready&&t.epoch==s.epoch&&generation==p.generation&&
                            (p.isolated||t.driver==this)&&stillEquipped(t.index,p.id)&&
                            (t.driver!=this||frameSeat.current(subject));
                        if(!ok){s.changed();stale=true;++prunedUpdates;}
                        else if(!audit&&!t.driver->currentFace()){
                            // Re-evaluate on the next sample, without invalidating
                            // unrelated equipment, resources or external leases.
                            for(auto& op:batch)if(op.driver==t.driver)op.row->evaluated=false;
                            t.driver->reusable=false;stale=true;++prunedUpdates;
                        }
                        // Even a rejected frame may have a prior solo pose to withdraw.
                        if(!p.isolated&&t.driver==this)direct=true;
                    }
                    // A solo player can acquire a neighbour between scanning and staging.
                    // Re-read the roster at the final write boundary. A failed check cannot
                    // grant direct writes. Neither a preview nor a readback writes a pose.
                    if(direct&&!audit&&!subject.preview()){
                        Roster final;final.primary=subject;readPeers(final);
                        if(final.count||final.unanchored||final.assembling||(final.selfRow&&final.uncertain)||
                           (lastSelfRow&&(lastSelfRow!=final.selfRow||lastSelfToken!=final.selfToken))){
                            withdraw=true;
                            for(auto& t:batch)if(t.driver==this&&!t.slot().active.isolated){
                                t.slot().changed();++rejectedDirect;stale=true;
                            }
                        }
                    }
                    return !stale;
                });
                uint64_t us=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count();
                if(audit){++auditBatches;++totalAuditBatches;auditUs+=us;}
                else {gpuUs+=us;peakWait=std::max(peakWait,us);++submits;++totalSubmits;}
                copies.clear();return true;
            }catch(const std::exception& ex){
                copies.clear();
                if(withdraw&&!gpu.broken)retireSolo();
                if(stale&&!gpu.broken&&!attempt){
                    std::erase_if(batch,[&](auto& t){return !t.slot().ready||(!audit&&!t.row->evaluated);});
                    if(batch.empty())return false;
                    continue;
                }
                auto now=GetTickCount64();
                for(auto& t:batch){
                    if(!audit)t.row->evaluated=false;
                    auto& s=t.slot();
                    if(gpu.broken&&s.ready)s.failed(now,ex.what(),t.index);
                }
                if(gpu.broken)status(L"渲染重连");
                return false;
            }
        }
        return false;
    }
    void commitGroup(){
        auto& updates=stagedCopies;
        if(!submitWave(updates,false))return;
        const auto tick=GetTickCount64();
        checks.clear();
        for(auto& t:updates){
            auto& r=*t.row;auto& s=t.slot();auto& p=s.active;
            r.last.swap(r.scratch);r.clearMirrorPose();r.serial=++writes;
            auto k=size_t(&r-p.rows.data());
            if(k<p.routes.size())p.routes[k].bindings->submitted.store(r.serial,std::memory_order_release);
            const bool edit=s.auditRevision!=t.revision;
            if(s.lastAudit&&tick-s.lastAudit<(edit?350:5000))continue;
            checks.push_back({t.driver,t.index,t.row,r.probe(p.vb.Get()),s.epoch,t.revision});
        }
        if(!submitWave(checks,true)){checks.clear();return;}
        unsigned verified=0;
        for(auto& t:checks){
            auto& s=t.slot();auto& r=*t.row;
            if(!s.ready||s.epoch!=t.epoch)continue;
            try{
                auto actual=r.mappedRead(gpu);++readbacks;
                check(actual==r.last,"GPU pose readback mismatch");
                s.lastAudit=tick;s.auditRevision=t.revision;
                r.auditSerial=r.serial;r.auditCRC=crc32(actual);r.auditAt=GetTickCount64();
                if(t.driver!=this){++verified;continue;}
                std::ostringstream evidence;
                evidence<<"verified mode="<<localFrame.input.mode<<" uploads="<<r.serial<<" crc="<<r.auditCRC<<" basis="<<(actual==r.mesh->neutral)<<" row="<<r.mesh->ordinal<<" "<<std::setprecision(9);
                for(auto& [name,value]:r.previous)if(value!=0)evidence<<name<<"="<<value<<" ";
                log(evidence.str());
                if(mirror::showing()&&(r.mesh->lod&1u)){
                    localFrame.audited[t.index]=&r;
                    log("mirror dx12 tick="+std::to_string(tick)+" upload="+std::to_string(r.serial)+" slot="+std::to_string(t.index)+" row="+std::to_string(r.mesh->ordinal)+" revision="+std::to_string(t.revision)+" generation="+std::to_string(generation)+
                        " epoch="+std::to_string(s.epoch)+" xyz="+std::to_string(mirror::positionsCRC(*mirror::positions(actual,r.mesh->stride)))+
                        (r.mesh->normalMode?" shading="+std::to_string(mirror::shadingCRC(*mirror::shadingStream(actual,r.mesh->stride))):""));
                }
            }catch(const std::exception& ex){
                if(!gpu.broken&&!stillEquipped(t.index,s.active.id))s.changed();
                else s.failed(tick,ex.what(),t.index);
            }
        }
        checks.clear();
        if(verified&&tick>=lastAuditTrace){
            log("peer batch verified="+std::to_string(verified));lastAuditTrace=tick+30000;
        }
    }
    void finishGroup(){
        ++frames;
        if(!stagedCopies.empty())commitGroup();
        stagedCopies.clear();
        if(!gpu.broken&&localFrame.profile&&currentFace())reflect(localFrame.input,*localFrame.profile,localFrame.revision,localFrame.audited);
        else mirror::invalidate();
        auto tick=GetTickCount64();
        if(tick>=lastReport+30000&&frames){
            log("timing frames="+std::to_string(frames)+" cpu_us="+std::to_string(cpuUs/frames)+" submits="+std::to_string(submits)+
                " upload_wait_us="+std::to_string(gpuUs/std::max<uint64_t>(submits,1))+" audits="+std::to_string(readbacks)+
                " cache="+std::to_string(cache.total)+" peak_wait_us="+std::to_string(peakWait)+" read_batches="+std::to_string(auditBatches)+
                " read_wait_us="+std::to_string(auditUs/std::max<uint64_t>(auditBatches,1))+" protected="+std::to_string(rejectedDirect)+
                " neutralized="+std::to_string(neutralized)+" pruned="+std::to_string(prunedUpdates)+" file_reads="+std::to_string(fileReads)+" file_shared="+std::to_string(fileShares)+" sample_us="+std::to_string(sampleUs/std::max<uint64_t>(groupCount,1)));
            lastReport=tick;frames=cpuUs=gpuUs=readbacks=submits=auditBatches=auditUs=peakWait=sampleUs=groupCount=0;
        }
    }
