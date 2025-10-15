#pragma once

#include <vector>
#include <string>
#include <map>
#include <memory>

// Forward declarations for existing structures
struct PTentry;
struct process;
struct FFL;

// TLB structure definition
struct TLB {
    int pid = -1;
    int pageno = -1;
    int frameno = -1;
    int time = 0;
    bool valid = false;
};

// API-friendly structures
struct SimRequest {
    std::string algorithm = "LRU";  // Default to LRU
    int numProcesses = 4;
    int maxPagesPerProcess = 5;
    int numFrames = 8;
    int tlbSize = 4;
    std::vector<std::vector<int>> referenceStrings;  // One per process
    bool autoGenerate = true;  // If true, generate reference strings automatically
};

struct SimStep {
    int timestamp;
    int processId;
    int pageNumber;
    std::string event;  // "request", "page_fault", "page_hit", "tlb_hit"
    std::vector<int> physicalMemory;  // Current frame allocation
    std::map<int, std::map<int, int>> pageTables;  // processId -> pageId -> frameId
    std::vector<TLB> tlb;  // TLB state
    std::vector<int> freeFrames;
    int pageFaultCount = 0;
    std::string message;  // Human readable message
};

struct SimResult {
    bool success = false;
    std::string errorMessage;
    std::vector<SimStep> steps;
    std::map<int, int> pageFaultCounts;  // processId -> fault count
    int totalPageFaults = 0;
    double totalExecutionTime = 0.0;
};

struct SimState {
    std::unique_ptr<SimResult> currentSimulation;
    int currentStep = 0;
    bool isRunning = false;
};

// Simulation wrapper class
class VirtualMemorySimulator {
private:
    // Simulation parameters
    int k, m, f, s;  // processes, max pages, frames, tlb size
    
    // Shared memory and IPC structures (adapted from original)
    int PTid, FFLid, MQ1id, MQ2id, MQ3id, PCBid;
    PTentry* pageTable;
    FFL* freeFrameList;
    process* processBlocks;
    std::vector<TLB> tlb;
    
    // Simulation state
    std::vector<SimStep> simulationSteps;
    std::map<int, int> pageFaultCounts;
    int timestamp;
    bool simulationComplete;
    int currentStepIndex;
    
    // Helper methods
    void initializeDataStructures();
    void cleanupDataStructures();
    void resetSimulation();
    SimStep createStep(int processId, int pageNum, const std::string& event, const std::string& message);
    void updatePhysicalMemory(int processId, int pageNum, int frameNum);
    void updatePageTable(int processId, int pageNum, int frameNum);
    void updateTLB(int processId, int pageNum, int frameNum);
    int findFreeFrame();
    int evictPage(int processId, int pageNum);
    bool checkTLB(int processId, int pageNum, int& frameNum);
    void addToTLB(int processId, int pageNum, int frameNum);
    
public:
    VirtualMemorySimulator();
    ~VirtualMemorySimulator();
    
    // Main API methods
    SimResult runSimulation(const SimRequest& request);
    SimStep getNextStep();
    SimStep getStep(int stepIndex);
    SimResult getCurrentResult();
    void reset();
    
    // Configuration
    void setAlgorithm(const std::string& algorithm);
    std::vector<std::vector<int>> generateReferenceStrings(int numProcesses, int maxPages);
    
    // State queries
    bool isSimulationComplete() const { return simulationComplete; }
    int getCurrentStep() const { return currentStepIndex; }
    int getTotalSteps() const { return simulationSteps.size(); }
};

// Global simulation state manager
class SimulationManager {
private:
    std::unique_ptr<VirtualMemorySimulator> simulator;
    
public:
    static SimulationManager& getInstance();
    
    SimResult startSimulation(const SimRequest& request);
    SimStep getNextStep();
    SimStep getStep(int index);
    SimResult getCurrentResult();
    void reset();
    bool isSimulationActive();
    
private:
    SimulationManager() = default;
    SimulationManager(const SimulationManager&) = delete;
    SimulationManager& operator=(const SimulationManager&) = delete;
};

// Utility functions
static std::string serializeSimResult(const SimResult& result);
static std::string serializeSimStep(const SimStep& step);
static SimRequest parseSimRequest(const std::string& json);
std::string generateReferenceString(int processId, int maxPages, int length = -1);
