#include "session.hpp"

#include <arpa/inet.h>

#include <algorithm>
#include <cstring>
#include <utility>

#include "node.hpp"

namespace ses {

Session::Session(boost::asio::ip::tcp::socket socket, Node& owner, int peer_id)
    : socket_(std::move(socket)), owner_(owner), peer_id_(peer_id) {}

void Session::start() {
    do_read_header();
}

void Session::send(const std::string& data) {
    auto self = shared_from_this();
    boost::asio::post(socket_.get_executor(), [this, self, data]() {
        // Frame = 4-byte length (network order) + payload
        uint32_t len = static_cast<uint32_t>(data.size());
        uint32_t len_net = htonl(len);
        std::string frame;
        frame.resize(4 + len);
        std::memcpy(frame.data(), &len_net, 4);
        std::memcpy(frame.data() + 4, data.data(), len);

        bool write_in_progress = !write_queue_.empty();
        write_queue_.push_back(std::move(frame));
        if (!write_in_progress) {
            do_write();
        }
    });
}

void Session::do_read_header() {
    auto self = shared_from_this();
    boost::asio::async_read(
        socket_, boost::asio::buffer(read_header_),
        [this, self](const boost::system::error_code& ec, std::size_t /*bytes_transferred*/) {
            if (ec) {
                socket_.close();
                return;
            }
            uint32_t len_net = 0;
            std::memcpy(&len_net, read_header_.data(), 4);
            std::size_t body_length = ntohl(len_net);
            do_read_body(body_length);
        });
}

void Session::do_read_body(std::size_t body_length) {
    read_body_.resize(body_length);
    auto self = shared_from_this();
    boost::asio::async_read(
        socket_, boost::asio::buffer(read_body_),
        [this, self](const boost::system::error_code& ec, std::size_t /*bytes_transferred*/) {
            if (ec) {
                socket_.close();
                return;
            }
            std::string payload(read_body_.begin(), read_body_.end());
            owner_.on_raw_message(peer_id_, payload);
            do_read_header();
        });
}

void Session::do_write() {
    auto self = shared_from_this();
    boost::asio::async_write(
        socket_, boost::asio::buffer(write_queue_.front()),
        [this, self](const boost::system::error_code& ec, std::size_t /*bytes_transferred*/) {
            if (ec) {
                socket_.close();
                return;
            }
            write_queue_.pop_front();
            if (!write_queue_.empty()) {
                do_write();
            }
        });
}

}  // namespace ses
