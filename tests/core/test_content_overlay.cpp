#include "doctest.h"

#include "ContentMemoryStorage.h"
#include "Core/Content/ContentOverlay.h"
#include "Core/Content/ContentStore.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
Content::Path P(const char* text)
{
    return *Content::Path::From(text);
}

// The installed content (an APK's assets) under an update's files, opened for one test case.
class OverlaidContent
{
public:
    OverlaidContent(ContentMemoryStorage::Files update, ContentMemoryStorage::Files installed,
                    Content::HiddenPaths hidden = {})
    {
        Content::Open(Content::OpenOverlay(
            ContentMemoryStorage::Open(std::make_shared<ContentMemoryStorage::Files>(std::move(update))),
            ContentMemoryStorage::Open(std::make_shared<ContentMemoryStorage::Files>(std::move(installed))),
            std::move(hidden)));
    }
    ~OverlaidContent()
    {
        Content::Close();
    }
};

std::vector<std::string> Names(std::string_view folder)
{
    std::vector<std::string> names;
    for (const Content::Entry& entry : Content::List(folder))
    {
        names.push_back(entry.name);
    }
    return names;
}
} // namespace

TEST_CASE("an updated file is read instead of the installed one [content]")
{
    OverlaidContent content({{"Data/Local/Text.json", "new"}},
                            {{"Data/Local/Text.json", "old"}, {"Data/Local/Other.json", "other"}});

    CHECK(Content::ReadAll(P("Data/Local/Text.json")) == "new");
    CHECK(Content::ReadAll(P("data/local/text.json")) == "new");
    CHECK(Content::ReadAll(P("Data/Local/Other.json")) == "other");
}

TEST_CASE("a folder lists the update's and the installed names once [content]")
{
    OverlaidContent content({{"Data/Interface/New.rml", "n"}, {"Data/Interface/Same.rml", "2"}},
                            {{"Data/Interface/Same.rml", "1"}, {"Data/Interface/Old.rml", "o"}, {"fonts/a.ttf", "f"}});

    CHECK(Names("Data/Interface") == std::vector<std::string>{"New.rml", "Old.rml", "Same.rml"});
    CHECK(Names("") == std::vector<std::string>{"Data", "fonts"});
    CHECK(Content::Exists(P("DATA/INTERFACE/NEW.RML")));
}

TEST_CASE("a file the update removed is gone from reads and listings [content]")
{
    OverlaidContent content({{"Data/Local/Kept.json", "k2"}},
                            {{"Data/Local/Kept.json", "k1"}, {"Data/Local/Removed.json", "r"}},
                            {"Data/Local/Removed.json"});

    CHECK_FALSE(Content::Exists(P("Data/Local/Removed.json")));
    CHECK_FALSE(Content::ReadAll(P("Data/Local/Removed.json")));
    CHECK(Names("Data/Local") == std::vector<std::string>{"Kept.json"});
}

TEST_CASE("the update's own file wins over a hidden path of the installed content [content]")
{
    OverlaidContent content({{"Data/a.txt", "update"}}, {{"Data/a.txt", "installed"}}, {"Data/a.txt"});

    CHECK(Content::ReadAll(P("Data/a.txt")) == "update");
}

TEST_CASE("the removed list has one path per line [content]")
{
    const Content::HiddenPaths hidden = Content::ParseHiddenPaths("Data/a.txt\r\n\nData/b c.txt\nfonts/x.ttf");

    CHECK(hidden == Content::HiddenPaths{"Data/a.txt", "Data/b c.txt", "fonts/x.ttf"});
    CHECK(Content::ParseHiddenPaths("").empty());
}

TEST_CASE("without an update folder the installed content is read as it is [content]")
{
    SDL_Storage* const installed =
        ContentMemoryStorage::Open(std::make_shared<ContentMemoryStorage::Files>(ContentMemoryStorage::Files{}));

    CHECK(Content::WithOverlayFolder(installed, "/nonexistent/mu-data-overlay") == installed);
    SDL_CloseStorage(installed);
}

TEST_CASE("the sound pack's files lie under the data update and over the installed ones [content]")
{
    const auto storage = [](ContentMemoryStorage::Files files)
    { return ContentMemoryStorage::Open(std::make_shared<ContentMemoryStorage::Files>(std::move(files))); };
    SDL_Storage* const withSounds = Content::OpenOverlay(
        storage({{"Data/Sound/aWind.wav", "wind"}}), storage({{"Data/Local/Text.json", "old"}}), {});
    Content::Open(Content::OpenOverlay(storage({{"Data/Local/Text.json", "new"}}), withSounds, {}));

    CHECK(Content::ReadAll(P("data/sound/awind.wav")) == "wind");
    CHECK(Content::ReadAll(P("Data/Local/Text.json")) == "new");
    CHECK(Names("Data") == std::vector<std::string>{"Local", "Sound"});
    Content::Close();
}
