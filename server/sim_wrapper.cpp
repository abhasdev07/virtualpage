#include "sim_wrapper.h"
#include "crow_all.h"
#include <iostream>
#include <sstream>
#include <random>
#include <algorithm>
#include <chrono>
#include <cstring>
#include <cstdlib>

// Simplified versions of the original structures for our wrapper
struct PTentry {
    int frame = -1;
    bool valid = false;
    int time = 0;
};

struct process {
    int pid;
    int m;  // max pages
    int allocount;  // allocated frames
    int usecount;   // used frames
};

struct FFL {
    int size;
    std::vector<int> frames;
};


// Global simulation manager instance
SimulationManager& SimulationManager::getInstance() {
    static SimulationManager instance;
    return instance;
}

// VirtualMemorySimulator Implementation
VirtualMemorySimulator::VirtualMemorySimulator() 
    : k(4), m(5), f(8), s(4), timestamp(0), simulationComplete(false), currentStepIndex(0) {
    tlb.resize(s);
    pageFaultCounts.clear();
}

VirtualMemorySimulator::~VirtualMemorySimulator() {
    cleanupDataStructures();
}

void VirtualMemorySimulator::initializeDataStructures() {
    // Initialize page table
    pageTable = new PTentry[k * m];
    for (int i = 0; i < k * m; i++) {
        pageTable[i] = PTentry();
    }
    
    // Initialize free frame list
    freeFrameList = new FFL();
    freeFrameList->size = f;
    freeFrameList->frames.resize(f);
    for (int i = 0; i < f; i++) {
        freeFrameList->frames[i] = i;
    }
    
    // Initialize process blocks
    processBlocks = new process[k];
    for (int i = 0; i < k; i++) {
        processBlocks[i].pid = i;
        processBlocks[i].m = m;
        processBlocks[i].allocount = std::max(1, f / k);  // Simple allocation
        processBlocks[i].usecount = 0;
    }
    
    // Initialize TLB
    tlb.resize(s);
    for (int i = 0; i < s; i++) {
        tlb[i] = TLB();
    }
    
    // Initialize page fault counts
    pageFaultCounts.clear();
    for (int i = 0; i < k; i++) {
        pageFaultCounts[i] = 0;
    }
}

void VirtualMemorySimulator::cleanupDataStructures() {
    delete[] pageTable;
    delete freeFrameList;
    delete[] processBlocks;
}

void VirtualMemorySimulator::resetSimulation() {
    simulationSteps.clear();
    timestamp = 0;
    simulationComplete = false;
    currentStepIndex = 0;
    pageFaultCounts.clear();
    for (int i = 0; i < k; i++) {
        pageFaultCounts[i] = 0;
    }
    
    // Reset data structures
    for (int i = 0; i < k * m; i++) {
        pageTable[i] = PTentry();
    }
    
    freeFrameList->size = f;
    for (int i = 0; i < f; i++) {
        freeFrameList->frames[i] = i;
    }
    
    for (int i = 0; i < k; i++) {
        processBlocks[i].usecount = 0;
    }
    
    for (int i = 0; i < s; i++) {
        tlb[i] = TLB();
    }
}

SimResult VirtualMemorySimulator::runSimulation(const SimRequest& request) {
    SimResult result;
    result.success = false;
    
    try {
        // Set simulation parameters
        k = request.numProcesses;
        m = request.maxPagesPerProcess;
        f = request.numFrames;
        s = request.tlbSize;
        currentStepIndex = 0;
        
        auto startTime = std::chrono::high_resolution_clock::now();
        
        initializeDataStructures();
        resetSimulation();
        
        std::vector<std::vector<int>> refStrings = request.referenceStrings;
        if (request.autoGenerate || refStrings.empty()) {
            refStrings = generateReferenceStrings(k, m);
        }
        
        // Run simulation step by step
        for (int processId = 0; processId < k; processId++) {
            for (int pageNum : refStrings[processId]) {
                timestamp++;
                
                // Create request step
                SimStep requestStep = createStep(processId, pageNum, "request", 
                    "Process " + std::to_string(processId) + " requests page " + std::to_string(pageNum));
                simulationSteps.push_back(requestStep);
                
                // Check if page is valid
                if (pageNum >= m || pageNum < 0) {
                    SimStep errorStep = createStep(processId, pageNum, "error",
                        "Invalid page reference: " + std::to_string(pageNum));
                    simulationSteps.push_back(errorStep);
                    continue;
                }
                
                // Check TLB first
                int frameNum = -1;
                if (checkTLB(processId, pageNum, frameNum)) {
                    // TLB hit
                    SimStep tlbStep = createStep(processId, pageNum, "tlb_hit",
                        "TLB hit for page " + std::to_string(pageNum) + " -> frame " + std::to_string(frameNum));
                    simulationSteps.push_back(tlbStep);
                } else if (pageTable[processId * m + pageNum].valid) {
                    // Page table hit
                    frameNum = pageTable[processId * m + pageNum].frame;
                    updateTLB(processId, pageNum, frameNum);
                    pageTable[processId * m + pageNum].time = timestamp;
                    
                    SimStep hitStep = createStep(processId, pageNum, "page_hit",
                        "Page hit for page " + std::to_string(pageNum) + " -> frame " + std::to_string(frameNum));
                    simulationSteps.push_back(hitStep);
                } else {
                    // Page fault
                    pageFaultCounts[processId]++;
                    
                    frameNum = findFreeFrame();
                    if (frameNum == -1) {
                        // Need to evict
                        frameNum = evictPage(processId, pageNum);
                    }
                    
                    updatePageTable(processId, pageNum, frameNum);
                    updateTLB(processId, pageNum, frameNum);
                    
                    SimStep faultStep = createStep(processId, pageNum, "page_fault",
                        "Page fault for page " + std::to_string(pageNum) + " -> frame " + std::to_string(frameNum));
                    simulationSteps.push_back(faultStep);
                }
            }
        }
        
        auto endTime = std::chrono::high_resolution_clock::now();
        result.totalExecutionTime = std::chrono::duration<double>(endTime - startTime).count();
        
        // Fill result
        result.success = true;
        result.steps = simulationSteps;
        result.pageFaultCounts = pageFaultCounts;
        result.totalPageFaults = 0;
        for (const auto& pair : pageFaultCounts) {
            result.totalPageFaults += pair.second;
        }
        
        simulationComplete = true;
        
    } catch (const std::exception& e) {
        result.errorMessage = "Simulation error: " + std::string(e.what());
        result.success = false;
    }
    
    cleanupDataStructures();
    return result;
}

SimStep VirtualMemorySimulator::createStep(int processId, int pageNum, const std::string& event, const std::string& message) {
    SimStep step;
    step.timestamp = timestamp;
    step.processId = processId;
    step.pageNumber = pageNum;
    step.event = event;
    step.message = message;
    step.pageFaultCount = pageFaultCounts[processId];
    
    // Current physical memory state
    step.physicalMemory.resize(f, -1);
    for (int i = 0; i < k; i++) {
        for (int j = 0; j < m; j++) {
            if (pageTable[i * m + j].valid) {
                step.physicalMemory[pageTable[i * m + j].frame] = i * m + j;
            }
        }
    }
    
    // Current page table state
    for (int i = 0; i < k; i++) {
        std::map<int, int> processTable;
        for (int j = 0; j < m; j++) {
            if (pageTable[i * m + j].valid) {
                processTable[j] = pageTable[i * m + j].frame;
            }
        }
        step.pageTables[i] = processTable;
    }
    
    // Current TLB state
    step.tlb = tlb;
    
    // Free frames
    step.freeFrames = freeFrameList->frames;
    step.freeFrames.resize(freeFrameList->size);
    
    return step;
}

void VirtualMemorySimulator::updatePhysicalMemory(int processId, int pageNum, int frameNum) {
    // Physical memory is updated automatically through page table
}

void VirtualMemorySimulator::updatePageTable(int processId, int pageNum, int frameNum) {
    int index = processId * m + pageNum;
    pageTable[index].frame = frameNum;
    pageTable[index].valid = true;
    pageTable[index].time = timestamp;
}

void VirtualMemorySimulator::updateTLB(int processId, int pageNum, int frameNum) {
    addToTLB(processId, pageNum, frameNum);
}

int VirtualMemorySimulator::findFreeFrame() {
    if (freeFrameList->size > 0) {
        int frame = freeFrameList->frames[freeFrameList->size - 1];
        freeFrameList->size--;
        return frame;
    }
    return -1;
}

int VirtualMemorySimulator::evictPage(int processId, int pageNum) {
    // Simple LRU eviction - find oldest page
    int minTime = 2147483647; // INT_MAX equivalent
    int evictProcess = -1, evictPage = -1;
    
    for (int i = 0; i < k; i++) {
        for (int j = 0; j < m; j++) {
            if (pageTable[i * m + j].valid && pageTable[i * m + j].time < minTime) {
                minTime = pageTable[i * m + j].time;
                evictProcess = i;
                evictPage = j;
            }
        }
    }
    
    if (evictProcess != -1) {
        int frame = pageTable[evictProcess * m + evictPage].frame;
        pageTable[evictProcess * m + evictPage].valid = false;
        
        // Remove from TLB if present
        for (auto& entry : tlb) {
            if (entry.valid && entry.pid == evictProcess && entry.pageno == evictPage) {
                entry.valid = false;
                break;
            }
        }
        
        return frame;
    }
    
    return 0; // Fallback
}

bool VirtualMemorySimulator::checkTLB(int processId, int pageNum, int& frameNum) {
    for (const auto& entry : tlb) {
        if (entry.valid && entry.pid == processId && entry.pageno == pageNum) {
            frameNum = entry.frameno;
            return true;
        }
    }
    return false;
}

void VirtualMemorySimulator::addToTLB(int processId, int pageNum, int frameNum) {
    // Find empty slot or LRU entry
    int emptySlot = -1;
    int lruSlot = 0;
    int minTime = tlb[0].time;
    
    for (int i = 0; i < s; i++) {
        if (!tlb[i].valid) {
            emptySlot = i;
            break;
        }
        if (tlb[i].time < minTime) {
            minTime = tlb[i].time;
            lruSlot = i;
        }
    }
    
    int slot = (emptySlot != -1) ? emptySlot : lruSlot;
    tlb[slot].pid = processId;
    tlb[slot].pageno = pageNum;
    tlb[slot].frameno = frameNum;
    tlb[slot].time = timestamp;
    tlb[slot].valid = true;
}

std::vector<std::vector<int>> VirtualMemorySimulator::generateReferenceStrings(int numProcesses, int maxPages) {
    std::vector<std::vector<int>> refStrings(numProcesses);
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> pageDist(0, maxPages - 1);
    std::uniform_int_distribution<> lengthDist(maxPages * 2, maxPages * 8);
    
    for (int i = 0; i < numProcesses; i++) {
        int length = lengthDist(gen);
        for (int j = 0; j < length; j++) {
            refStrings[i].push_back(pageDist(gen));
        }
    }
    
    return refStrings;
}

// SimulationManager Implementation
SimResult SimulationManager::startSimulation(const SimRequest& request) {
    simulator = std::unique_ptr<VirtualMemorySimulator>(new VirtualMemorySimulator());
    return simulator->runSimulation(request);
}

SimStep SimulationManager::getNextStep() {
    if (simulator) {
        return simulator->getNextStep();
    }
    return SimStep();
}

SimStep SimulationManager::getStep(int index) {
    if (simulator) {
        return simulator->getStep(index);
    }
    return SimStep();
}

SimResult SimulationManager::getCurrentResult() {
    if (simulator) {
        return simulator->getCurrentResult();
    }
    return SimResult();
}

void SimulationManager::reset() {
    simulator.reset();
}

bool SimulationManager::isSimulationActive() {
    return simulator != nullptr;
}

// VirtualMemorySimulator additional methods
SimStep VirtualMemorySimulator::getNextStep() {
    if (currentStepIndex < simulationSteps.size()) {
        return simulationSteps[currentStepIndex++];
    }
    return SimStep();
}

SimStep VirtualMemorySimulator::getStep(int stepIndex) {
    if (stepIndex >= 0 && stepIndex < simulationSteps.size()) {
        return simulationSteps[stepIndex];
    }
    return SimStep();
}

SimResult VirtualMemorySimulator::getCurrentResult() {
    SimResult result;
    result.success = true;
    result.steps = simulationSteps;
    result.pageFaultCounts = pageFaultCounts;
    result.totalPageFaults = 0;
    for (const auto& pair : pageFaultCounts) {
        result.totalPageFaults += pair.second;
    }
    return result;
}

void VirtualMemorySimulator::reset() {
    resetSimulation();
}

// Utility functions
static std::string serializeSimResult(const SimResult& result) {
    std::ostringstream oss;
    oss << "{";
    oss << "\"success\":" << (result.success ? "true" : "false") << ",";
    oss << "\"totalPageFaults\":" << result.totalPageFaults << ",";
    oss << "\"totalExecutionTime\":" << result.totalExecutionTime << ",";
    
    if (!result.success) {
        oss << "\"errorMessage\":\"" << result.errorMessage << "\",";
    }
    
    oss << "\"steps\":[";
    for (size_t i = 0; i < result.steps.size(); i++) {
        if (i > 0) oss << ",";
        oss << serializeSimStep(result.steps[i]);
    }
    oss << "]";
    
    oss << "}";
    return oss.str();
}

static std::string serializeSimStep(const SimStep& step) {
    std::ostringstream oss;
    oss << "{";
    oss << "\"timestamp\":" << step.timestamp << ",";
    oss << "\"processId\":" << step.processId << ",";
    oss << "\"pageNumber\":" << step.pageNumber << ",";
    oss << "\"event\":\"" << step.event << "\",";
    oss << "\"message\":\"" << step.message << "\",";
    oss << "\"pageFaultCount\":" << step.pageFaultCount << ",";
    
    oss << "\"physicalMemory\":[";
    for (size_t i = 0; i < step.physicalMemory.size(); i++) {
        if (i > 0) oss << ",";
        oss << step.physicalMemory[i];
    }
    oss << "]";
    
    oss << "}";
    return oss.str();
}

static SimRequest parseSimRequest(const std::string& json) {
    SimRequest request;
    // Simple JSON parsing - in a real implementation, use a proper JSON library
    // For now, return default values
    return request;
}
