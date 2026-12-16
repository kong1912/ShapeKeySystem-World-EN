// Called on the pose worker. Never call engine methods from an ABI client.
struct CombineMount {
    ActorRef subject{};
    uint64_t encounter{},anchor{},token{},scan{},id{};
    std::array<uint64_t,5> epochs{},models{},attachments{};
    bool operator==(const CombineMount&)const=default;
};
