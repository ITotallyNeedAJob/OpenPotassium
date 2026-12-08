#pragma once
// Transport surface reconstructed from 0x180325AD0 (WSAIoctl), the
// WrappedWebSocket RTTI class, and the SetBaseUrl / FullUrl / RequestAsync /
// PostAsync string blobs.

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>

#include <curl/curl.h>

namespace ix {
class WebSocket;
}

#ifndef POTASSIUM_VERSION
#define POTASSIUM_VERSION "v2.7.1"
#endif

namespace potassium::net {

struct Response {
    CURLcode    code = CURLE_OK;
    long        http_status = 0;
    std::string body;
    std::string error;
};

// WrappedWebSocket. Owns one ix::WebSocket, queues outbound frames behind a
// mutex, and lets ixwebsocket drive reconnection.
class Socket {
public:
    explicit Socket(std::string url);
    ~Socket();

    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;

    void set_handler(std::function<void(const std::string&)> handler);
    void start();
    void stop();
    void send(std::string message);

private:
    void flush();

    // Frames held while the handshake is in flight. Chosen, not recovered: the
    // binary has a bound here but the immediate was not lifted. The eviction
    // policy (drop oldest) is reconstructed; the depth is a reconstruction
    // default. See the provenance note at the top of src/net/socket.cpp.
    static constexpr std::size_t kMaxQueued = 1024;

    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class Client {
public:
    static constexpr std::size_t kMaxResponseBytes = 8u << 20;

    Client();
    ~Client();
    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;

    void        set_base_url(std::string url);
    std::string full_url(std::string_view path) const;

    static std::string local_address();

    Response post(std::string_view path, std::string_view body,
                  std::string_view content_type = "application/json");

    void start(std::string_view ws_path);
    void stop();
    void send(std::string message);

private:
    static std::size_t write_cb(char* data, std::size_t size, std::size_t count, void* user);

    mutable std::mutex      mutex_;
    std::string             base_url_;
    std::unique_ptr<Socket> socket_;
    std::thread             thread_;
    std::atomic<bool>       running_{false};
};

}  // namespace potassium::net
