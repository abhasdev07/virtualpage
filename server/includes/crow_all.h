// Simplified Crow-like header for our virtual memory simulator
// This is a minimal implementation to get the server running

#pragma once

#include <iostream>
#include <string>
#include <map>
#include <vector>
#include <sstream>
#include <functional>
#include <memory>
#include <regex>
#include <fstream>
#include <cstring>
#include <climits>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
#endif

namespace crow {
    class response {
    public:
        int code = 200;
        std::string body;
        std::map<std::string, std::string> headers;
        
        response() = default;
        
        response(int code, const std::string& body) : code(code), body(body) {}
        
        response& add_header(const std::string& key, const std::string& value) {
            headers[key] = value;
            return *this;
        }
        
        response& set_header(const std::string& key, const std::string& value) {
            headers[key] = value;
            return *this;
        }
    };
    
    class request {
    public:
        std::string method;
        std::string url;
        std::string body;
        std::map<std::string, std::string> headers;
        std::map<std::string, std::string> url_params;
        
        std::string get_header_value(const std::string& key) const {
            auto it = headers.find(key);
            return it != headers.end() ? it->second : "";
        }
    };
    
    template<typename Func>
    class route_handler {
    public:
        Func handler;
        std::string pattern;
        
        route_handler(const std::string& pattern, Func handler) 
            : pattern(pattern), handler(handler) {}
    };
    
    class SimpleApp {
    private:
        std::vector<std::unique_ptr<route_handler<std::function<response(const request&)>>>> routes;
        int serverPort;
        bool running;
        
        std::string parse_url_params(const std::string& url, const std::string& pattern, 
                                   std::map<std::string, std::string>& params) {
            // Simple parameter extraction for our use case
            std::regex pattern_regex(pattern);
            std::smatch matches;
            
            if (std::regex_match(url, matches, pattern_regex)) {
                // Extract named groups if any
                for (size_t i = 1; i < matches.size(); ++i) {
                    params["param" + std::to_string(i-1)] = matches[i].str();
                }
                return matches[0].str();
            }
            return "";
        }
        
        response handle_request(const request& req) {
            for (auto& route : routes) {
                std::map<std::string, std::string> params;
                if (parse_url_params(req.url, route->pattern, params).length() > 0) {
                    request modified_req = req;
                    modified_req.url_params = params;
                    return route->handler(modified_req);
                }
            }
            return response(404, "Not Found");
        }
        
        void server_loop() {
#ifdef _WIN32
            WSADATA wsaData;
            WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif
            
            int server_fd = socket(AF_INET, SOCK_STREAM, 0);
            if (server_fd < 0) {
                std::cerr << "Socket creation failed" << std::endl;
                return;
            }
            
            int opt = 1;
            setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));
            
            struct sockaddr_in address;
            address.sin_family = AF_INET;
            address.sin_addr.s_addr = INADDR_ANY;
            address.sin_port = htons(serverPort);
            
            if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
                std::cerr << "Bind failed" << std::endl;
                return;
            }
            
            if (listen(server_fd, 10) < 0) {
                std::cerr << "Listen failed" << std::endl;
                return;
            }
            
            std::cout << "Server running on port " << serverPort << std::endl;
            
            while (running) {
                struct sockaddr_in client_address;
                socklen_t client_len = sizeof(client_address);
                int client_fd = accept(server_fd, (struct sockaddr*)&client_address, &client_len);
                
                if (client_fd < 0) continue;
                
                char buffer[4096] = {0};
                recv(client_fd, buffer, 4095, 0);
                
                std::string request_str(buffer);
                request req = parse_request(request_str);
                response res = handle_request(req);
                
                std::string response_str = build_response(res);
                send(client_fd, response_str.c_str(), response_str.length(), 0);
                
#ifdef _WIN32
                closesocket(client_fd);
#else
                close(client_fd);
#endif
            }
            
#ifdef _WIN32
            closesocket(server_fd);
            WSACleanup();
#else
            close(server_fd);
#endif
        }
        
        request parse_request(const std::string& request_str) {
            request req;
            std::istringstream stream(request_str);
            std::string line;
            
            // Parse first line
            if (std::getline(stream, line)) {
                std::istringstream line_stream(line);
                line_stream >> req.method >> req.url;
            }
            
            // Parse headers
            while (std::getline(stream, line) && line != "\r") {
                size_t pos = line.find(':');
                if (pos != std::string::npos) {
                    std::string key = line.substr(0, pos);
                    std::string value = line.substr(pos + 1);
                    // Trim whitespace
                    key.erase(0, key.find_first_not_of(" \t\r\n"));
                    key.erase(key.find_last_not_of(" \t\r\n") + 1);
                    value.erase(0, value.find_first_not_of(" \t\r\n"));
                    value.erase(value.find_last_not_of(" \t\r\n") + 1);
                    req.headers[key] = value;
                }
            }
            
            // Parse body
            std::string body_line;
            while (std::getline(stream, body_line)) {
                req.body += body_line + "\n";
            }
            if (!req.body.empty() && req.body.back() == '\n') {
                req.body.pop_back();
            }
            
            return req;
        }
        
        std::string build_response(const response& res) {
            std::ostringstream oss;
            oss << "HTTP/1.1 " << res.code << " ";
            
            switch (res.code) {
                case 200: oss << "OK"; break;
                case 404: oss << "Not Found"; break;
                case 500: oss << "Internal Server Error"; break;
                default: oss << "Unknown"; break;
            }
            oss << "\r\n";
            
            for (const auto& header : res.headers) {
                oss << header.first << ": " << header.second << "\r\n";
            }
            
            if (res.headers.find("Content-Type") == res.headers.end()) {
                oss << "Content-Type: application/json\r\n";
            }
            
            oss << "Content-Length: " << res.body.length() << "\r\n";
            oss << "\r\n";
            oss << res.body;
            
            return oss.str();
        }
        
    public:
        SimpleApp(int port = 8080) : serverPort(port), running(false) {}
        
        SimpleApp& route(const std::string& pattern, std::function<response(const request&)> handler) {
            routes.push_back(std::unique_ptr<route_handler<std::function<response(const request&)>>>(new route_handler<std::function<response(const request&)>>(pattern, handler)));
            return *this;
        }
        
        SimpleApp& port(int port) {
            this->serverPort = port;
            return *this;
        }
        
        void run() {
            running = true;
            server_loop();
        }
        
        void stop() {
            running = false;
        }
    };
    
    // Convenience functions
    response json(const std::string& json_str) {
        return response(200, json_str).set_header("Content-Type", "application/json");
    }
    
    response error(int code, const std::string& message) {
        return response(code, "{\"error\":\"" + message + "\"}").set_header("Content-Type", "application/json");
    }
}

// Global app instance
extern crow::SimpleApp app;
