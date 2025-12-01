#pragma once

#include <array>
#include <deque>
#include <memory>
#include <string>
#include <vector>

#include <boost/asio.hpp>

namespace ses {

class Node;

class Session : public std::enable_shared_from_this<Session> {
public:
    Session(boost::asio::ip::tcp::socket socket, Node& owner, int peer_id);

    void start();
    void send(const std::string& data);

    int peer_id() const { return peer_id_; }

private:
    void do_read_header();
    void do_read_body(std::size_t body_length);
    void do_write();

    boost::asio::ip::tcp::socket socket_;
    Node& owner_;
    int peer_id_;

    std::array<char, 4> read_header_{};
    std::vector<char> read_body_;
    std::deque<std::string> write_queue_;
};

}  // namespace ses
