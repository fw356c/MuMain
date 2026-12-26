// Downloads and caches the heroes' avatars on a thread of its own, never the game's: a request loads the cached
// picture (when asked), checks it with the server (If-None-Match) and hands back what to show. The game thread takes
// the results once a frame.
#pragma once

#include <condition_variable>
#include <cstdint>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

namespace Network::Avatar
{
// A decoded picture: straight-alpha RGBA, row after row.
struct AvatarPicture
{
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> rgba;
};

struct AvatarUpdate
{
    enum class Kind
    {
        // Show `picture` for the character.
        Show,
        // The character has no avatar: show the class emblem.
        Remove,
    };
    std::string characterName;
    Kind kind = Kind::Show;
    AvatarPicture picture;
};

class AvatarFetcher
{
public:
    // Never destroyed: its thread may be waiting on the server when the process ends.
    static AvatarFetcher& Instance();

    // Checks `characterName`'s avatar at `url` (AvatarRules.h's AvatarUrl); with `showCached`, its cached picture is
    // handed back first, before the server answers.
    void Request(const std::string& url, const std::string& characterName, bool showCached);
    // What to show since the last call, oldest first.
    std::vector<AvatarUpdate> TakeUpdates();

private:
    struct Job
    {
        std::string url;
        std::string characterName;
        bool showCached = false;
    };

    AvatarFetcher();
    void Run();
    void Process(const Job& job);
    void Deliver(AvatarUpdate update);

    std::mutex m_mutex;
    std::condition_variable m_wake;
    std::deque<Job> m_jobs;
    std::vector<AvatarUpdate> m_updates;
};
} // namespace Network::Avatar
