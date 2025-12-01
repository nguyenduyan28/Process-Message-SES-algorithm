#include "node.hpp"

#include <boost/asio/ip/address.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <spdlog/spdlog.h>

#include <utility>

namespace ses {

namespace {
using boost::asio::ip::tcp;
}

Node::Node(int self_id,
           boost::asio::io_context& io,
           const PeerInfo& self,
           const std::vector<PeerInfo>& peers,
           SesProcessState& ses_state,
           Logger& logger)
    : self_id_(self_id),
      io_(io),
      acceptor_(io, tcp::endpoint(boost::asio::ip::make_address(self.host), self.port)),
      peers_(peers),
      ses_state_(ses_state),
      logger_(logger) {}

void Node::start() {
    start_accept();
    connect_to_peers();
}

void Node::send_message_to(int peer_id, const SesMessage& msg) {
    std::shared_ptr<Session> session;
    {
        std::lock_guard<std::mutex> lock(sessions_mutex_);
        auto it = sessions_.find(peer_id);
        if (it != sessions_.end()) {
            session = it->second;
        }
    }
    if (!session) {
        spdlog::warn("No session to peer {}", peer_id);
        return;
    }

    const auto data = serialize_message(msg);
    session->send(data);
    logger_.log_send(msg, ses_state_.clock());
}

void Node::on_raw_message(int peer_id, const std::string& raw) {
    try {
        auto msg = deserialize_message(raw);
        logger_.log_receive(msg, ses_state_.clock());
        ses_state_.on_receive(msg);
        logger_.log_buffer(msg, ses_state_.clock(), "causal condition not met or awaiting order");
        auto delivered = ses_state_.try_deliver();
        for (const auto& d : delivered) {
            logger_.log_unbuffer(d, ses_state_.clock());
            logger_.log_deliver(d, ses_state_.clock());
        }
    } catch (const std::exception& e) {
        spdlog::error("Failed to handle raw message from {}: {}", peer_id, e.what());
    }
}

void Node::start_accept() {
    auto self = shared_from_this();
    acceptor_.async_accept(
        [this, self](const boost::system::error_code& ec, tcp::socket socket) {
            if (!ec) {
                handle_accept(std::move(socket));
            }
            start_accept();
        });
}

void Node::handle_accept(tcp::socket socket) {
    int peer_id = -1;
    try {
        auto remote_ep = socket.remote_endpoint();
        auto remote_addr = remote_ep.address().to_string();
        auto remote_port = remote_ep.port();
        for (const auto& p : peers_) {
            if (p.host == remote_addr && p.port == remote_port) {
                peer_id = p.id;
                break;
            }
        }
    } catch (const std::exception& e) {
        spdlog::warn("Could not determine peer id on accept: {}", e.what());
    }

    auto session = std::make_shared<Session>(std::move(socket), *this, peer_id);
    if (peer_id >= 0) {
        std::lock_guard<std::mutex> lock(sessions_mutex_);
        sessions_[peer_id] = session;
    }
    session->start();
}

void Node::connect_to_peers() {
    for (const auto& peer : peers_) {
        if (peer.id == self_id_) {
            continue;
        }
        if (peer.id < self_id_) {
            continue;  // Avoid duplicate connections
        }

        auto socket = std::make_shared<tcp::socket>(io_);
        tcp::endpoint endpoint(boost::asio::ip::make_address(peer.host), peer.port);

        auto self = shared_from_this();
        socket->async_connect(
            endpoint,
            [this, self, socket, peer](const boost::system::error_code& ec) {
                if (ec) {
                    spdlog::warn("Failed to connect to peer {} at {}:{}: {}", peer.id, peer.host, peer.port, ec.message());
                    return;
                }
                auto session = std::make_shared<Session>(std::move(*socket), *this, peer.id);
                {
                    std::lock_guard<std::mutex> lock(sessions_mutex_);
                    sessions_[peer.id] = session;
                }
                session->start();
            });
    }
}

}  // namespace ses
