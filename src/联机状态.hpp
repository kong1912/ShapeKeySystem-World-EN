#pragma once
#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
namespace sks {
// Data exchanged with the panel thread is immutable, anonymous and has no
// profile handles, native objects, account identifiers or write targets.
struct HunterStatus {
    unsigned slot{},confidence{},warmup{},retries{};
    bool local{},keyed{},independent{},healthy{},automatic{},drawn{},touched{},probe{},shortHold{};
    uint64_t ageDraw{},ageChange{},ageSample{},wait{};
    std::string suit,scheme;
    std::wstring status,fault;
    unsigned npc{},joints{};bool compatible{},feline{},integrated{},closedRest{},cinematic{};
};
struct OnlineStatus {
    std::vector<HunterStatus> people;
    uint64_t published{},bytes{},peak{},budget{},recycles{},denials{},attempts{},retry{},prepareUs{};
    unsigned keyed{},separate{},npcs{};
    int detail{};
    bool invalid{},loading{},renderer{};
    std::wstring setup;
};
}
