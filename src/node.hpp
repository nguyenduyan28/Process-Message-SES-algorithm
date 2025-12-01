#pragma once

#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include <boost/asio.hpp>

#include "config.hpp"
#include "logger.hpp"
#include "message.hpp"
#include "ses_clock.hpp"
#include "session.hpp"

namespace ses {

class Node : public std::enable_shared_from_this<Node> {
public:
    Node(int self_id,
         boost::asio::io_context& io,
         const PeerInfo& self,
         const std::vector<PeerInfo>& peers,
         SesProcessState& ses_state,
         Logger& logger);

    void start();

    void send_message_to(int peer_id, const SesMessage& msg);

    void on_raw_message(int peer_id, const std::string& raw);

private:
    void start_accept();
    void handle_accept(boost::asio::ip::tcp::socket socket);
    void connect_to_peers();

    int self_id_;
    boost::asio::io_context& io_;
    boost::asio::ip::tcp::acceptor acceptor_;

    std::vector<PeerInfo> peers_;
    SesProcessState& ses_state_;
    Logger& logger_;

    std::mutex sessions_mutex_;
    std::unordered_map<int, std::shared_ptr<Session>> sessions_;
};

}  // namespace ses
