#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Plain HTTP downloads through the network library (ClientLibrary's ConnectionManager_HttpGet), on every target: the
// phone has no libcurl. Blocks until the answer arrives or the time is up, so it is called from a thread of its own.
namespace DotNetBridge
{
struct HttpResponse
{
    // The HTTP status, or 0 when no answer came (no network, a timeout, an older library without the export).
    int status = 0;
    // The body of a 200 answer.
    std::vector<std::uint8_t> body;
    // The answer's ETag, as sent (quotes included); empty for none.
    std::string etag;
};

// GET `url` (ASCII), sending `ifNoneMatch` as If-None-Match when it isn't empty.
HttpResponse HttpGet(const std::string& url, const std::string& ifNoneMatch, int timeoutMilliseconds);
} // namespace DotNetBridge
