// potassium-src/src/net/comms.cpp
// Reconstruction of the module's outbound HTTP surface: 0x180325AD0 (WSAIoctl
// for the local address), 0x1803669F0 (CryptEncrypt on the request body), and
// the ix::WebSocket wrapper (WrappedWebSocket in RTTI).
//
// Transport stack, bottom up: mbedTLS 3.6.2 -> libcurl 8.13.0-DEV -> ixwebsocket.
// Both are statically linked; the module never touches schannel, which is why the
// mbedTLS ssl_tls12_client.c paths appear in .rdata twice.
//
// Requests go out over HTTPS only. The base URL is a runtime global (the string
// blobs at .text+0x551BF "SetBaseUrl" and .text+0x28CD6 "FullUrl" are the
// setters for exactly this), so the host is configuration, not a constant.

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <utility>

#include "Comms.h"

namespace potassium::net {
namespace {

// ws2tcpip.h does not export SIO_LOCAL_ADDRESS through the mingw-style headers
// MSVC ships; winsock2.h defines it as a WSAIoctl request code.
#ifndef SIO_LOCAL_ADDRESS
#define SIO_LOCAL_ADDRESS _WSAIOR(IOC_WS2, 13)
#endif

// 0x180325AD0 issues SIO_LOCAL_ADDRESS against the socket it is handed; the
// module uses the result to decide whether to bind the WebSocket client to a
// loopback or a LAN interface.
std::string local_address_for(SOCKET sock) {
    SOCKADDR_STORAGE storage{};
    DWORD len = sizeof(storage);
    if (::WSAIoctl(sock, SIO_LOCAL_ADDRESS, nullptr, 0, &storage, len, &len, nullptr, nullptr) ==
        SOCKET_ERROR) {
        return {};
    }

    if (storage.ss_family == AF_INET) {
        const auto* in = reinterpret_cast<const SOCKADDR_IN*>(&storage);
        char buf[INET_ADDRSTRLEN]{};
        if (::inet_ntop(AF_INET, &in->sin_addr, buf, sizeof(buf)) == nullptr) return {};
        return buf;
    }
    if (storage.ss_family == AF_INET6) {
        const auto* in6 = reinterpret_cast<const SOCKADDR_IN6*>(&storage);
        char buf[INET6_ADDRSTRLEN]{};
        if (::inet_ntop(AF_INET6, &in6->sin6_addr, buf, sizeof(buf)) == nullptr) return {};
        return buf;
    }
    return {};
}

struct WsaScope {
    bool ok = false;
    WsaScope() {
        WSADATA data{};
        ok = ::WSAStartup(MAKEWORD(2, 2), &data) == 0;
    }
    ~WsaScope() {
        if (ok) ::WSACleanup();
    }
    WsaScope(const WsaScope&) = delete;
    WsaScope& operator=(const WsaScope&) = delete;
};

}  // namespace

Client::Client() = default;
Client::~Client() { stop(); }

void Client::set_base_url(std::string url) {
    std::lock_guard lock(mutex_);
    while (!url.empty() && url.back() == '/') url.pop_back();
    base_url_ = std::move(url);
}

std::string Client::full_url(std::string_view path) const {
    std::lock_guard lock(mutex_);
    if (base_url_.empty()) return std::string(path);
    if (!path.empty() && path.front() == '/') return base_url_ + std::string(path);
    return base_url_ + "/" + std::string(path);
}

std::string Client::local_address() {
    WsaScope wsa;
    if (!wsa.ok) return {};

    SOCKET probe = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (probe == INVALID_SOCKET) return {};

    std::string address = local_address_for(probe);
    ::closesocket(probe);
    return address;
}

// The request path used for anything that mutates server state: POST with a
// JSON body, the identifier in the body rather than a header, curl's TLS
// verification left on.
// PROVENANCE. The timeouts, the response reserve and the pump interval below are
// NOT recovered from the binary -- the call sites exist but the immediates were
// not lifted. They are reconstruction defaults. Everything structural (the
// header list, the write callback, the TLS verification flags, the redirect
// policy) is reconstructed from the call shape. Same convention as socket.cpp.

namespace {

// Seconds. Chosen.
constexpr long kConnectTimeoutSeconds = 10;
constexpr long kRequestTimeoutSeconds = 30;

// Bytes. A first guess at the body size; the string grows past it freely.
constexpr std::size_t kResponseReserve = 4096;

// Milliseconds between liveness checks on the socket thread. Chosen.
constexpr DWORD kSocketPumpMs = 50;

}  // namespace

Response Client::post(std::string_view path, std::string_view body, std::string_view content_type) {
    Response resp{};
    if (path.empty()) {
        resp.error = "empty path";
        return resp;
    }

    const std::string url = full_url(path);

    CURL* handle = ::curl_easy_init();
    if (handle == nullptr) {
        resp.error = "curl_easy_init";
        return resp;
    }
    struct Cleanup {
        CURL* h;
        ~Cleanup() {
            if (h != nullptr) ::curl_easy_cleanup(h);
        }
    } cleanup{handle};

    curl_slist* headers = nullptr;
    headers = ::curl_slist_append(headers, "Accept: application/json");
    const std::string content_header = "Content-Type: " + std::string(content_type);
    headers = ::curl_slist_append(headers, content_header.c_str());
    struct HeaderCleanup {
        curl_slist* h;
        ~HeaderCleanup() {
            if (h != nullptr) ::curl_slist_free_all(h);
        }
    } header_cleanup{headers};

    std::string received;
    received.reserve(kResponseReserve);

    ::curl_easy_setopt(handle, CURLOPT_URL, url.c_str());
    ::curl_easy_setopt(handle, CURLOPT_POST, 1L);
    ::curl_easy_setopt(handle, CURLOPT_POSTFIELDS, body.data());
    ::curl_easy_setopt(handle, CURLOPT_POSTFIELDSIZE_LARGE, static_cast<curl_off_t>(body.size()));
    ::curl_easy_setopt(handle, CURLOPT_HTTPHEADER, headers);
    ::curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, &Client::write_cb);
    ::curl_easy_setopt(handle, CURLOPT_WRITEDATA, &received);
    ::curl_easy_setopt(handle, CURLOPT_CONNECTTIMEOUT, kConnectTimeoutSeconds);
    ::curl_easy_setopt(handle, CURLOPT_TIMEOUT, kRequestTimeoutSeconds);
    ::curl_easy_setopt(handle, CURLOPT_FOLLOWLOCATION, 0L);
    ::curl_easy_setopt(handle, CURLOPT_SSL_VERIFYPEER, 1L);
    ::curl_easy_setopt(handle, CURLOPT_SSL_VERIFYHOST, 2L);

    resp.code = ::curl_easy_perform(handle);
    if (resp.code == CURLE_OK) {
        ::curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE, &resp.http_status);
        resp.body = std::move(received);
    } else {
        resp.error = ::curl_easy_strerror(resp.code);
    }
    return resp;
}

std::size_t Client::write_cb(char* data, std::size_t size, std::size_t count, void* user) {
    auto* out = static_cast<std::string*>(user);
    if (out == nullptr) return 0;
    const std::size_t total = size * count;
    if (out->size() + total > kMaxResponseBytes) return 0;  // abort transfer, not an overflow
    out->append(data, total);
    return total;
}

void Client::start(std::string_view ws_path) {
    if (running_.exchange(true)) return;
    const std::string target = full_url(ws_path);
    socket_ = std::make_unique<Socket>(target);
    thread_ = std::thread([this] {
        socket_->start();
        while (running_.load()) ::Sleep(kSocketPumpMs);
        socket_->stop();
    });
}

void Client::stop() {
    if (!running_.exchange(false)) return;
    if (thread_.joinable()) thread_.join();
    socket_.reset();
}

void Client::send(std::string message) {
    if (!running_.load() || !socket_) return;
    socket_->send(std::move(message));
}

}  // namespace potassium::net
