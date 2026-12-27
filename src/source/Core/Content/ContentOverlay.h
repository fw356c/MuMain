#pragma once

#include <string>
#include <string_view>
#include <unordered_set>

struct SDL_Storage;

// Content that a target updates after it was installed, read before the installed content: the Android app downloads
// the data files that changed since its APK into its own storage (docs/build/android/README.md, "Updates").
namespace Content
{
// Paths of the base content ('/' separators, as stored) that the overlay hides: files a later build removed.
using HiddenPaths = std::unordered_set<std::string>;

// A storage that reads `overlay` first and `base` for what the overlay lacks; a folder lists the names of both, without
// the hidden paths of the base. Takes over both storages (null when either is null; both are closed then).
SDL_Storage* OpenOverlay(SDL_Storage* overlay, SDL_Storage* base, HiddenPaths hidden);

// The hidden paths of a list file: one path per line, '\n' or "\r\n"; empty lines are skipped.
HiddenPaths ParseHiddenPaths(std::string_view text);

// `base` under the overlay kept in `folder` (an absolute path): its files in folder/root, the base paths it hides in
// folder/removed.txt. Without a folder/root folder, `base` itself. Takes over `base`.
SDL_Storage* WithOverlayFolder(SDL_Storage* base, const std::string& folder);
} // namespace Content
