#include "stdafx.h"
#include "Dotnet/HttpGet.h"

#include "Dotnet/Connection.h"

#include <coreclr_delegates.h>

namespace DotNetBridge
{
namespace
{
using HttpResponseCallback = void(CORECLR_DELEGATE_CALLTYPE*)(void* context, int status, const std::uint8_t* body,
                                                              int bodyLength, const char16_t* etag);
using ManagedHttpGet = int(CORECLR_DELEGATE_CALLTYPE*)(const char16_t* url, const char16_t* ifNoneMatch,
                                                       int timeoutMilliseconds, HttpResponseCallback onResponse,
                                                       void* context);

// The addresses and entity tags are ASCII: a URL is percent-encoded, an ETag a quoted token.
std::u16string WidenAscii(const std::string& text)
{
    return std::u16string(text.begin(), text.end());
}

std::string NarrowAscii(const char16_t* text)
{
    std::string narrow;
    for (; text != nullptr && *text != u'\0'; ++text)
    {
        if (*text < 0x80)
            narrow.push_back(static_cast<char>(*text));
    }
    return narrow;
}

void CORECLR_DELEGATE_CALLTYPE TakeResponse(void* context, int status, const std::uint8_t* body, int bodyLength,
                                            const char16_t* etag)
{
    auto* response = static_cast<HttpResponse*>(context);
    response->status = status;
    if (body != nullptr && bodyLength > 0)
        response->body.assign(body, body + bodyLength);
    response->etag = NarrowAscii(etag);
}
} // namespace

HttpResponse HttpGet(const std::string& url, const std::string& ifNoneMatch, int timeoutMilliseconds)
{
    HttpResponse response;
    // An optional export: a library from before it downloads nothing.
    const auto httpGet = LoadManagedSymbol<ManagedHttpGet>("ConnectionManager_HttpGet");
    if (httpGet == nullptr)
        return response;
    const std::u16string wideUrl = WidenAscii(url);
    const std::u16string wideTag = WidenAscii(ifNoneMatch);
    const int status = httpGet(wideUrl.c_str(), wideTag.c_str(), timeoutMilliseconds, &TakeResponse, &response);
    response.status = status;
    return response;
}
} // namespace DotNetBridge
