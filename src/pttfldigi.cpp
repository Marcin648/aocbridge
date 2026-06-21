#include "pttfldigi.hpp"

#include <httplib.h>
#include <pugixml.hpp>

std::string _rpc_method_call(const std::string& method_name) {
    pugi::xml_document doc;

    auto decl = doc.append_child(pugi::node_declaration);
    decl.append_attribute("version") = "1.0";

    auto call_node = doc.append_child("methodCall");
    call_node.append_child("methodName").text().set(method_name.c_str());

    std::ostringstream oss;
    doc.save(oss, "", pugi::format_default);
    return oss.str();
}

PTTfldigi::PTTfldigi() {
    rpc_method_main_get_trx_status = _rpc_method_call("main.get_trx_status");
}

PTTfldigi::~PTTfldigi() {
    this->close();
}

void PTTfldigi::thread_func() {
    printf("Starting fldigi RPC client for %s:%d\n", host.c_str(), port);

    httplib::Client client(host.c_str(), port);
    client.set_connection_timeout(1, 0);
    client.set_read_timeout(1, 0);
    
    client.set_keep_alive(true);

    pugi::xml_document doc;

    while (running) {
        auto response = client.Post("/", rpc_method_main_get_trx_status, "text/xml");
        auto now = std::chrono::steady_clock::now();
        if (response) {
            if (response->status == 200 && doc.load_string(response->body.c_str())) {
                auto value_node = doc.child("methodResponse").child("params").child("param").child("value");
                std::string status = value_node.text().get();
                state = (status == "tx" || status == "tune");
                std::this_thread::sleep_until(now + poll_interval);
            } else {
                printf("fldigi RPC client failed with status: %d\n", response->status);
                state = false;
                std::this_thread::sleep_for(std::chrono::seconds(1));
            }
        } else {
            printf("fldigi RPC client connection error: %s\n", httplib::to_string(response.error()).c_str());
            state = false;
            std::this_thread::sleep_for(std::chrono::seconds(30));
        }
    }
}

bool PTTfldigi::open(const char* host, u16 port) {
    this->host = host;
    this->port = port;

    running = true;
    server_thread = std::thread(&PTTfldigi::thread_func, this);
    return true;
}

bool PTTfldigi::close() {
    running = false;
    if (server_thread.joinable()) {
        server_thread.join();
    }
    return true;
}

bool PTTfldigi::get() {
    return state;
}