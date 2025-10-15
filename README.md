# Virtual Memory Simulator - Interactive Web Application

A sophisticated demand-paged virtual memory simulation with a modern, interactive web interface. This project demonstrates virtual memory management concepts including page faults, TLB (Translation Lookaside Buffer), and various page replacement algorithms.

## 🌟 Features

### Backend (C++ REST API)
- **High-Performance Simulation**: Multi-process virtual memory simulation using Unix IPC
- **RESTful API**: Clean REST endpoints for simulation control and data retrieval
- **Real-time Processing**: Step-by-step simulation with detailed state tracking
- **Multiple Algorithms**: Support for LRU, FIFO, and LFU page replacement algorithms
- **Comprehensive Logging**: Detailed event logging and statistics tracking

### Frontend (Modern Web Interface)
- **Interactive Dashboard**: Beautiful, responsive web interface
- **Real-time Visualization**: Live memory state visualization with animations
- **Step-by-step Control**: Navigate through simulation steps manually or with auto-play
- **Professional UI**: Modern design with dark mode support and smooth animations
- **Comprehensive Statistics**: Real-time performance metrics and analytics
- **Event Logging**: Detailed event log with filtering and search capabilities

## 🚀 Quick Start

### Prerequisites
- **C++17 Compiler**: g++ or clang++ with C++17 support
- **Make**: Build system
- **pthread**: Threading library (usually included with C++ compilers)
- **Web Browser**: Modern browser with JavaScript support

### Building the Project

```bash
# Clone the repository
git clone <repository-url>
cd Demand-Paged-Virtual-Memory-Implementation

# Build all components (including the new web server)
make all

# Or build just the server
make server
```

### Running the Application

1. **Start the REST API Server**:
```bash
./server/vm-simulator-server
```

2. **Access the Web Interface**:
   - Open your browser and navigate to: `http://localhost:8080`
   - The interactive dashboard will load automatically

3. **Configure and Run Simulation**:
   - Set your desired parameters in the control panel
   - Click "Start Simulation" to begin
   - Use the navigation controls to step through the simulation
   - Monitor real-time statistics and event logs

## 📖 How to Use

### Configuration Options
- **Number of Processes**: 1-10 concurrent processes
- **Physical Frames**: 1-20 frames in physical memory
- **Max Pages per Process**: 1-20 pages per process
- **TLB Size**: 1-10 entries in Translation Lookaside Buffer
- **Page Replacement Algorithm**: Choose from LRU, FIFO, or LFU

### Navigation Controls
- **Previous/Next**: Step through simulation manually
- **Auto Play**: Automatically advance through steps
- **Reset**: Clear current simulation and start fresh
- **Pause**: Pause auto-play mode

### Visualization Features
- **Physical Memory**: Real-time visualization of frame allocation
- **TLB State**: Current Translation Lookaside Buffer contents
- **Page Tables**: Individual page table states for each process
- **Event Log**: Detailed chronological log of all memory operations

### Keyboard Shortcuts
- `Space`: Toggle auto-play
- `←/→`: Previous/Next step
- `R`: Reset simulation
- `Esc`: Close modals

## 🏗️ Architecture

### System Components

```
┌─────────────────┐    HTTP/REST    ┌──────────────────┐    ┌─────────────────┐
│   Web Browser   │ ◄──────────────► │   C++ REST API   │ ◄─► │  Simulation Core │
│   (Frontend)    │                 │    (Server)      │    │   (Original)    │
└─────────────────┘                 └──────────────────┘    └─────────────────┘
```

### File Structure

```
├── server/                    # REST API Server
│   ├── includes/
│   │   └── crow_all.h        # Web framework header
│   ├── server.cpp            # Main server application
│   └── sim_wrapper.h/cpp     # Simulation wrapper
├── web/                      # Frontend
│   ├── index.html            # Main web interface
│   ├── styles.css            # Modern CSS styling
│   └── app.js                # Interactive JavaScript
├── master.cpp                # Original simulation master
├── mmu.cpp                   # Memory Management Unit
├── process.cpp               # Process implementation
├── sched.cpp                 # Scheduler implementation
├── Makefile                  # Build configuration
└── README.md                 # This file
```

## 🔧 API Endpoints

The REST API provides the following endpoints:

| Method | Endpoint | Description |
|--------|----------|-------------|
| `GET` | `/api/health` | Health check |
| `POST` | `/api/simulate` | Start new simulation |
| `GET` | `/api/status` | Get simulation status |
| `GET` | `/api/steps` | Get all simulation steps |
| `GET` | `/api/steps/{n}` | Get specific step |
| `POST` | `/api/reset` | Reset simulation |

### Example API Usage

```bash
# Start simulation
curl -X POST http://localhost:8080/api/simulate \
  -H "Content-Type: application/json" \
  -d '{"numProcesses":4,"numFrames":8,"maxPagesPerProcess":5,"tlbSize":4,"algorithm":"LRU"}'

# Get simulation status
curl http://localhost:8080/api/status

# Get specific step
curl http://localhost:8080/api/steps/5
```

## 🎨 UI Features

### Modern Design
- **Responsive Layout**: Works on desktop, tablet, and mobile
- **Dark Mode Support**: Automatic dark/light theme detection
- **Smooth Animations**: Professional transitions and micro-interactions
- **Accessibility**: WCAG compliant design with keyboard navigation

### Interactive Elements
- **Real-time Updates**: Live visualization of memory state changes
- **Toast Notifications**: User feedback for all actions
- **Modal Dialogs**: Help documentation and settings
- **Progress Indicators**: Visual feedback for long operations

### Professional Features
- **Statistics Dashboard**: Comprehensive performance metrics
- **Event Logging**: Detailed chronological event tracking
- **Export Capabilities**: Save simulation results (future enhancement)
- **Settings Persistence**: User preferences saved locally

## 🧪 Educational Value

This simulator demonstrates key computer science concepts:

### Virtual Memory Concepts
- **Page Faults**: When requested pages are not in physical memory
- **TLB (Translation Lookaside Buffer)**: Cache for page table entries
- **Page Replacement Algorithms**: LRU, FIFO, LFU strategies
- **Memory Fragmentation**: Effects of different allocation strategies

### System Programming
- **Inter-Process Communication**: Message queues and shared memory
- **Process Scheduling**: Round-robin scheduling implementation
- **Memory Management**: Dynamic allocation and deallocation
- **Signal Handling**: Process synchronization and cleanup

### Web Development
- **RESTful APIs**: Clean separation of concerns
- **Real-time Communication**: HTTP-based state synchronization
- **Modern JavaScript**: ES6+ features and async programming
- **Responsive Design**: Mobile-first CSS Grid and Flexbox

## 🔬 Technical Details

### Performance Characteristics
- **Simulation Speed**: Processes thousands of memory operations per second
- **Memory Efficiency**: Optimized data structures for large simulations
- **Network Latency**: Minimal overhead for real-time updates
- **Browser Compatibility**: Works on all modern browsers

### Security Considerations
- **CORS Support**: Cross-origin resource sharing enabled
- **Input Validation**: Server-side parameter validation
- **Error Handling**: Comprehensive error reporting and recovery
- **Resource Limits**: Protection against resource exhaustion

## 🛠️ Development

### Building from Source

```bash
# Debug build with verbose output
make clean && make all

# Build only the server with debug symbols
g++ -g -std=c++17 -Iserver/includes server/server.cpp server/sim_wrapper.cpp -o server/vm-simulator-server -lpthread

# Run with debugging
gdb ./server/vm-simulator-server
```

### Customization

The simulation can be extended with:
- **New Page Replacement Algorithms**: Add to `sim_wrapper.cpp`
- **Additional Statistics**: Extend the `SimResult` structure
- **Custom Visualizations**: Modify the frontend components
- **API Endpoints**: Add new routes in `server.cpp`

## 📊 Performance Metrics

The simulator tracks comprehensive performance metrics:

- **Page Fault Rate**: Percentage of memory accesses causing page faults
- **Hit Ratio**: TLB and page table hit percentages
- **Memory Utilization**: Percentage of physical frames in use
- **Execution Time**: Total simulation runtime
- **Throughput**: Memory operations per second

## 🤝 Contributing

Contributions are welcome! Please:

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Add tests if applicable
5. Submit a pull request

## 📄 License

This project is open source. See the license file for details.

## 🙏 Acknowledgments

- Original simulation implementation for the core memory management logic
- Crow C++ framework for the web server foundation
- Modern web standards for the responsive frontend
- Educational computer science community for virtual memory concepts

---

**Ready to explore virtual memory management? Start the server and open your browser to `http://localhost:8080`!** 🚀