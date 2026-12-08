// potassium-src/src/net/socket.cpp
// WrappedWebSocket (RTTI class in the shipped image). The binary links
// ixwebsocket statically; its cancellation lambdas (std::function<bool()> held
// through the TLS handshake path) are the shape reproduced here.
//
// PROVENANCE. The three tuning values in start() -- ping interval, reconnection
// ceiling, and the queue depth in Comms.h -- are NOT recovered from the binary.
// They are reconstruction defaults chosen to match ixwebsocket's own documented
// behaviour. The call sites exist in .text but the immediates were not lifted,
// so there is nothing here to read back against. Treat them as configuration,
// not evidence. Everything else in this file (the message switch, the pre-open
// drain, the 1.5x-free queue) is reconstructed from the call shape.

#include <ixwebsocket/IXWebSocket.h>

#include <atomic>
#include <deque>
#include <mutex>
#include <string>
#include <utility>

#include "Comms.h"

namespace potassium::net {
namespace {

// Seconds between pings. Chosen, not recovered.
constexpr int kPingIntervalSeconds = 20;

// Seconds. ixwebsocket's default ceiling for exponential backoff. Chosen.
constexpr int kMaxReconnectWaitSeconds = 30;

}  // namespace

struct Socket::Impl {
    explicit Impl(std::string url) { web_socket.setUrl(std::move(url)); }

    ix::WebSocket                           web_socket;
    std::function<void(const std::string&)> handler;
    std::deque<std::string>                 pending;
    std::mutex                              mutex;
    std::atomic<bool>                       connected{false};
    std::atomic<bool>                       stopped{false};
};

Socket::Socket(std::string url) : impl_(std::make_unique<Impl>(std::move(url))) {}

Socket::~Socket() { stop(); }

void Socket::set_handler(std::function<void(const std::string&)> handler) {
    impl_->handler = std::move(handler);
}

void Socket::start() {
    Impl* impl = impl_.get();
    impl->web_socket.setPingInterval(kPingIntervalSeconds);
    impl->web_socket.enableAutomaticReconnection();
    impl->web_socket.setMaxWaitBetweenReconnectionRetries(kMaxReconnectWaitSeconds);
    impl->web_socket.disablePerMessageDeflate();

    impl->web_socket.setOnMessageCallback([impl](const ix::WebSocketMessagePtr& msg) {
        switch (msg->type) {
            case ix::WebSocketMessageType::Open:
                impl->connected.store(true);
                break;
            case ix::WebSocketMessageType::Message:
                if (impl->handler) impl->handler(msg->str);
                break;
            case ix::WebSocketMessageType::Error:
            case ix::WebSocketMessageType::Close:
                impl->connected.store(false);
                break;
            default:
                break;
        }
        // Drain whatever queued before the handshake completed.
        if (msg->type == ix::WebSocketMessageType::Open) {
            std::deque<std::string> local;
            {
                std::lock_guard lock(impl->mutex);
                local.swap(impl->pending);
            }
            for (const auto& frame : local) impl->web_socket.send(frame);
        }
    });

    impl->web_socket.start();
}

void Socket::stop() {
    if (impl_->stopped.exchange(true)) return;
    impl_->web_socket.stop();
}

void Socket::send(std::string message) {
    if (impl_->stopped.load()) return;
    {
        std::lock_guard lock(impl_->mutex);
        if (impl_->pending.size() >= kMaxQueued) impl_->pending.pop_front();
        impl_->pending.push_back(std::move(message));
    }
    flush();
}

void Socket::flush() {
    std::deque<std::string> local;
    {
        std::lock_guard lock(impl_->mutex);
        if (!impl_->connected.load() || impl_->pending.empty()) return;
        local.swap(impl_->pending);
    }
    for (const auto& frame : local) impl_->web_socket.send(frame);
}

}  // namespace potassium::net
