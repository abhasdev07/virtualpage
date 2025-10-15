#include "includes/crow_all.h"
#include "sim_wrapper.h"
#include <iostream>
#include <sstream>
#include <thread>
#include <chrono>

// Global simulation manager
SimulationManager& simManager = SimulationManager::getInstance();

// CORS headers for web requests
crow::response addCorsHeaders(const crow::response& response) {
    auto newResponse = response;
    newResponse.add_header("Access-Control-Allow-Origin", "*");
    newResponse.add_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
    newResponse.add_header("Access-Control-Allow-Headers", "Content-Type, Authorization");
    return newResponse;
}

// Parse JSON-like request body (simplified)
SimRequest parseRequestBody(const std::string& body) {
    SimRequest request;
    
    // Simple JSON parsing for our specific use case
    // In a real implementation, use a proper JSON library like nlohmann/json
    
    // Default values
    request.numProcesses = 4;
    request.maxPagesPerProcess = 5;
    request.numFrames = 8;
    request.tlbSize = 4;
    request.algorithm = "LRU";
    request.autoGenerate = true;
    
    // Try to extract values from JSON-like string
    std::istringstream iss(body);
    std::string line;
    
    while (std::getline(iss, line)) {
        // Remove whitespace and quotes
        line.erase(0, line.find_first_not_of(" \t\r\n"));
        line.erase(line.find_last_not_of(" \t\r\n") + 1);
        
        if (line.find("\"numProcesses\"") != std::string::npos) {
            size_t pos = line.find(":");
            if (pos != std::string::npos) {
                std::string value = line.substr(pos + 1);
                value.erase(0, value.find_first_not_of(" \t\r\n"));
                value.erase(value.find_last_not_of(" \t\r\n,}") + 1);
                request.numProcesses = std::stoi(value);
            }
        }
        else if (line.find("\"maxPagesPerProcess\"") != std::string::npos) {
            size_t pos = line.find(":");
            if (pos != std::string::npos) {
                std::string value = line.substr(pos + 1);
                value.erase(0, value.find_first_not_of(" \t\r\n"));
                value.erase(value.find_last_not_of(" \t\r\n,}") + 1);
                request.maxPagesPerProcess = std::stoi(value);
            }
        }
        else if (line.find("\"numFrames\"") != std::string::npos) {
            size_t pos = line.find(":");
            if (pos != std::string::npos) {
                std::string value = line.substr(pos + 1);
                value.erase(0, value.find_first_not_of(" \t\r\n"));
                value.erase(value.find_last_not_of(" \t\r\n,}") + 1);
                request.numFrames = std::stoi(value);
            }
        }
        else if (line.find("\"tlbSize\"") != std::string::npos) {
            size_t pos = line.find(":");
            if (pos != std::string::npos) {
                std::string value = line.substr(pos + 1);
                value.erase(0, value.find_first_not_of(" \t\r\n"));
                value.erase(value.find_last_not_of(" \t\r\n,}") + 1);
                request.tlbSize = std::stoi(value);
            }
        }
        else if (line.find("\"algorithm\"") != std::string::npos) {
            size_t pos = line.find(":");
            if (pos != std::string::npos) {
                std::string value = line.substr(pos + 1);
                value.erase(0, value.find_first_not_of(" \t\r\n\""));
                value.erase(value.find_last_not_of(" \t\r\n\",}") + 1);
                request.algorithm = value;
            }
        }
    }
    
    return request;
}

// API Endpoints

// Health check endpoint
crow::response healthCheck(const crow::request& req) {
    std::ostringstream oss;
    oss << "{\"status\":\"healthy\",\"timestamp\":\"" << std::time(nullptr) << "\",\"service\":\"Virtual Memory Simulator API\"}";
    return addCorsHeaders(crow::json(oss.str()));
}

// Start simulation endpoint
crow::response startSimulation(const crow::request& req) {
    try {
        SimRequest request = parseRequestBody(req.body);
        
        // Validate request
        if (request.numProcesses < 1 || request.numProcesses > 10) {
            return addCorsHeaders(crow::error(400, "Invalid number of processes (1-10)"));
        }
        if (request.numFrames < 1 || request.numFrames > 20) {
            return addCorsHeaders(crow::error(400, "Invalid number of frames (1-20)"));
        }
        if (request.maxPagesPerProcess < 1 || request.maxPagesPerProcess > 20) {
            return addCorsHeaders(crow::error(400, "Invalid max pages per process (1-20)"));
        }
        
        SimResult result = simManager.startSimulation(request);
        
        if (result.success) {
            return addCorsHeaders(crow::json(serializeSimResult(result)));
        } else {
            return addCorsHeaders(crow::error(500, result.errorMessage));
        }
        
    } catch (const std::exception& e) {
        return addCorsHeaders(crow::error(500, "Internal server error: " + std::string(e.what())));
    }
}

// Get simulation status
crow::response getSimulationStatus(const crow::request& req) {
    try {
        if (!simManager.isSimulationActive()) {
            std::ostringstream oss;
            oss << "{\"active\":false,\"message\":\"No simulation running\"}";
            return addCorsHeaders(crow::json(oss.str()));
        }
        
        SimResult result = simManager.getCurrentResult();
        std::ostringstream oss;
        oss << "{\"active\":true,\"totalSteps\":" << result.steps.size() 
            << ",\"totalPageFaults\":" << result.totalPageFaults 
            << ",\"executionTime\":" << result.totalExecutionTime << "}";
        return addCorsHeaders(crow::json(oss.str()));
        
    } catch (const std::exception& e) {
        return addCorsHeaders(crow::error(500, "Internal server error: " + std::string(e.what())));
    }
}

// Get specific simulation step
crow::response getSimulationStep(const crow::request& req) {
    try {
        if (!simManager.isSimulationActive()) {
            return addCorsHeaders(crow::error(404, "No simulation running"));
        }
        
        // Extract step index from URL (simplified)
        std::string url = req.url;
        size_t lastSlash = url.find_last_of('/');
        if (lastSlash == std::string::npos) {
            return addCorsHeaders(crow::error(400, "Invalid step index"));
        }
        
        std::string stepStr = url.substr(lastSlash + 1);
        int stepIndex = std::stoi(stepStr);
        
        SimStep step = simManager.getStep(stepIndex);
        if (step.timestamp == 0 && step.processId == 0 && step.pageNumber == 0) {
            return addCorsHeaders(crow::error(404, "Step not found"));
        }
        
        return addCorsHeaders(crow::json(serializeSimStep(step)));
        
    } catch (const std::exception& e) {
        return addCorsHeaders(crow::error(500, "Internal server error: " + std::string(e.what())));
    }
}

// Get all simulation steps
crow::response getAllSteps(const crow::request& req) {
    try {
        if (!simManager.isSimulationActive()) {
            return addCorsHeaders(crow::error(404, "No simulation running"));
        }
        
        SimResult result = simManager.getCurrentResult();
        
        std::ostringstream oss;
        oss << "{\"steps\":[";
        for (size_t i = 0; i < result.steps.size(); i++) {
            if (i > 0) oss << ",";
            oss << serializeSimStep(result.steps[i]);
        }
        oss << "]}";
        
        return addCorsHeaders(crow::json(oss.str()));
        
    } catch (const std::exception& e) {
        return addCorsHeaders(crow::error(500, "Internal server error: " + std::string(e.what())));
    }
}

// Reset simulation
crow::response resetSimulation(const crow::request& req) {
    try {
        simManager.reset();
        return addCorsHeaders(crow::json("{\"message\":\"Simulation reset successfully\"}"));
        
    } catch (const std::exception& e) {
        return addCorsHeaders(crow::error(500, "Internal server error: " + std::string(e.what())));
    }
}

// Serve static files (for the web frontend)
crow::response serveStaticFile(const crow::request& req) {
    std::string filename = req.url;
    if (filename == "/" || filename.empty()) {
        filename = "/index.html";
    }
    
    // Remove leading slash
    if (filename[0] == '/') {
        filename = filename.substr(1);
    }
    
    // Security: prevent directory traversal
    if (filename.find("..") != std::string::npos) {
        return addCorsHeaders(crow::error(403, "Forbidden"));
    }
    
    // Serve from web directory
    std::string filepath = "../web/" + filename;
    
    std::ifstream file(filepath, std::ios::binary);
    if (!file) {
        return addCorsHeaders(crow::error(404, "File not found"));
    }
    
    std::ostringstream buffer;
    buffer << file.rdbuf();
    std::string content = buffer.str();
    
    // Determine content type
    std::string contentType = "text/plain";
    if (filename.size() >= 5 && filename.substr(filename.size() - 5) == ".html") contentType = "text/html";
    else if (filename.size() >= 4 && filename.substr(filename.size() - 4) == ".css") contentType = "text/css";
    else if (filename.size() >= 3 && filename.substr(filename.size() - 3) == ".js") contentType = "application/javascript";
    else if (filename.size() >= 5 && filename.substr(filename.size() - 5) == ".json") contentType = "application/json";
    
    auto response = crow::response(200, content);
    response.set_header("Content-Type", contentType);
    return addCorsHeaders(response);
}

int main() {
    std::cout << "Starting Virtual Memory Simulator API Server..." << std::endl;
    
    crow::SimpleApp app(8080);
    
    // API Routes
    app.route("/api/health", healthCheck);
    app.route("/api/simulate", startSimulation);
    app.route("/api/status", getSimulationStatus);
    app.route("/api/steps", getAllSteps);
    app.route("/api/steps/(.*)", getSimulationStep);
    app.route("/api/reset", resetSimulation);
    
    // Static file serving
    app.route("/(.*)", serveStaticFile);
    
    std::cout << "Server ready! Access the web interface at: http://localhost:8080" << std::endl;
    std::cout << "API endpoints:" << std::endl;
    std::cout << "  GET  /api/health     - Health check" << std::endl;
    std::cout << "  POST /api/simulate   - Start simulation" << std::endl;
    std::cout << "  GET  /api/status     - Get simulation status" << std::endl;
    std::cout << "  GET  /api/steps      - Get all simulation steps" << std::endl;
    std::cout << "  GET  /api/steps/{n}  - Get specific step" << std::endl;
    std::cout << "  POST /api/reset      - Reset simulation" << std::endl;
    
    try {
        app.run();
    } catch (const std::exception& e) {
        std::cerr << "Server error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
