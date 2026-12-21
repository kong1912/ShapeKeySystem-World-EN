// Worker-only identity. These addresses are comparison tokens, not retained
// game objects. Never carry a claim over to a different keyed attachment.
struct CombinePiece {
    uint64_t epoch{},model{},part{};
    npc::Attachment npcPart{}; // includes both render and logical paths, alias digest
    uintptr_t backing{},rows{},indices{},resource{},decoded{};
    uint64_t va{},generation{};
    unsigned size{};
    bool operator==(const CombinePiece&)const=default;
    static CombinePiece describe(const Slot& s,bool keyedOnly){
        if(!s.ready)return {};
        const auto& p=s.active;
        // An unkeyed NPC part or optional face cannot affect a plan: fresh.add enumerates only
        // active rows. Remove it from both the bind and acceptance comparisons.
        // A formerly keyed slot going missing still changes its tuple to {}.
        if(keyedOnly&&p.rows.empty())return {};
        const auto& e=p.id;
        CombinePiece result{s.epoch,e.model,e.part};
        if(keyedOnly){
            result.npcPart=e.attachment;
            result.backing=e.backing;result.rows=e.rows;result.indices=e.indices;
            result.resource=reinterpret_cast<uintptr_t>(e.resource);result.va=e.va;
            result.generation=p.generation;result.size=e.size;
            result.decoded=reinterpret_cast<uintptr_t>(p.model.get());
        }
        return result;
    }
};
struct CombineMount {
    ActorRef subject{};
    uint64_t encounter{},anchor{},token{},scan{},id{};
    std::array<CombinePiece,modelSlots> pieces{};
    uintptr_t npcSkeleton{};
    unsigned npcJointCount{};
    bool noFaceInput{};
    bool operator==(const CombineMount&)const=default;
};
