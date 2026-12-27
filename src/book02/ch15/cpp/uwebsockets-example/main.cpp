#include <uWebSockets/App.h>

#include <iostream>


struct UserData
{
    std::string user_name;
};


int main()
{
    uWS::SSLApp({.key_file_name = "key.pem", .cert_file_name = "cert.pem", .passphrase = "1234"})
        .get("/", [](auto* res, auto* req) { res->end("Hello world!"); })
        .ws<UserData>(
            "/ws/*",
            {
                .compression = uWS::CompressOptions(uWS::DEDICATED_COMPRESSOR_4KB | uWS::DEDICATED_DECOMPRESSOR),
                .maxPayloadLength = 16 * 1024 * 1024,
                .idleTimeout = 600,
                .maxBackpressure = 16 * 1024 * 1024,
                .closeOnBackpressureLimit = false,
                .resetIdleTimeoutOnSend = true,
                .sendPingsAutomatically = true,
                .upgrade =
                    [](auto* res, auto* req, auto* context)
                {
                    std::string user_name(req->getQuery("user_name"));
                    std::cout << "Upgrade with user \"" << user_name << "\"" << std::endl;
                    // if (user_name.empty())
                    // {
                    //    res->writeStatus("401 Unauthorized")->end("Missing userId");
                    //    return;
                    // }
                    res->template upgrade<UserData>(
                        {.user_name = std::move(user_name)}, req->getHeader("sec-websocket-key"),
                        req->getHeader("sec-websocket-protocol"), req->getHeader("sec-websocket-extensions"), context);
                },
                .open =
                    [](auto* ws)
                {
                    const UserData* data = ws->getUserData();
                    std::cout << "Connection user \"" << data->user_name << "\"" << std::endl;
                },
                .message =
                    [](auto* ws, std::string_view message, uWS::OpCode opCode)
                {
                    std::cout << message << std::endl;
                    ws->send("FUCK", uWS::OpCode::TEXT);
                },
                .dropped =
                    [](auto* /*ws*/, std::string_view /*message*/, uWS::OpCode /*opCode*/)
                {
                    /* A message was dropped due to set maxBackpressure and closeOnBackpressureLimit limit */
                },
                .drain = [](auto* ws) {},
                .ping = [](auto* ws, std::string_view pingmes) {},
                .pong = [](auto* ws, std::string_view pongmes) {},
                .close =
                    [](auto* ws, int code, std::string_view message)
                {
                    auto* data = ws->getUserData();
                    std::cout << "User \"" << data->user_name << "\" has disconnected!" << std::endl;
                },
            })
        .listen(
            3000,
            [](auto* listen_socket)
            {
                if (listen_socket)
                {
                    std::cout << "Listening on port " << 3000 << std::endl;
                }
                else
                {
                    std::cout << "Failed to listen on port 3000" << std::endl;
                }
            })
        .run();
}
