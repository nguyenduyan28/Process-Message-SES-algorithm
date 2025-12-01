#pragma once

#include <memory>
#include <string>
#include <vector>

#include <boost/asio.hpp>

#include "config.hpp"
#include "logger.hpp"
#include "node.hpp"
#include "sender.hpp"
#include "ses_clock.hpp"

namespace ses {

class App {
public:
    App(int my_id, const std::string& config_path);

    int run();

private:
    AppConfig config_;
    PeerInfo self_;
    boost::asio::io_context io_;
    SesProcessState ses_state_;
    Logger logger_;
    std::shared_ptr<Node> node_;
};

}  // namespace ses
