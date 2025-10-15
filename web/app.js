// Virtual Memory Simulator - Interactive Frontend
class VirtualMemorySimulator {
    constructor() {
        this.apiBase = 'http://localhost:8080/api';
        this.currentSimulation = null;
        this.currentStep = 0;
        this.isAutoPlaying = false;
        this.autoPlayInterval = null;
        this.settings = this.loadSettings();
        
        this.initializeElements();
        this.bindEvents();
        this.initializeUI();
    }
    
    initializeElements() {
        // Control elements
        this.numProcessesInput = document.getElementById('numProcesses');
        this.numFramesInput = document.getElementById('numFrames');
        this.maxPagesInput = document.getElementById('maxPages');
        this.tlbSizeInput = document.getElementById('tlbSize');
        this.algorithmSelect = document.getElementById('algorithm');
        
        // Buttons
        this.startSimBtn = document.getElementById('startSimBtn');
        this.pauseSimBtn = document.getElementById('pauseSimBtn');
        this.resetSimBtn = document.getElementById('resetSimBtn');
        this.prevStepBtn = document.getElementById('prevStepBtn');
        this.nextStepBtn = document.getElementById('nextStepBtn');
        this.autoPlayBtn = document.getElementById('autoPlayBtn');
        this.clearLogBtn = document.getElementById('clearLogBtn');
        this.helpBtn = document.getElementById('helpBtn');
        this.settingsBtn = document.getElementById('settingsBtn');
        this.saveSettingsBtn = document.getElementById('saveSettingsBtn');
        
        // Status elements
        this.statusIndicator = document.getElementById('statusIndicator');
        this.statusText = document.getElementById('statusText');
        this.stepCounter = document.getElementById('stepCounter');
        
        // Visualization elements
        this.physicalMemory = document.getElementById('physicalMemory');
        this.tlb = document.getElementById('tlb');
        this.pageTables = document.getElementById('pageTables');
        
        // Statistics elements
        this.totalPageFaults = document.getElementById('totalPageFaults');
        this.executionTime = document.getElementById('executionTime');
        this.hitRatio = document.getElementById('hitRatio');
        this.memoryUtilization = document.getElementById('memoryUtilization');
        
        // Event log
        this.eventLog = document.getElementById('eventLog');
        
        // Modals
        this.helpModal = document.getElementById('helpModal');
        this.settingsModal = document.getElementById('settingsModal');
        this.loadingOverlay = document.getElementById('loadingOverlay');
        this.toastContainer = document.getElementById('toastContainer');
        
        // Settings inputs
        this.animationSpeedInput = document.getElementById('animationSpeed');
        this.autoPlaySpeedInput = document.getElementById('autoPlaySpeed');
        this.showAnimationsInput = document.getElementById('showAnimations');
        this.detailedLogsInput = document.getElementById('detailedLogs');
    }
    
    bindEvents() {
        // Control buttons
        this.startSimBtn.addEventListener('click', () => this.startSimulation());
        this.pauseSimBtn.addEventListener('click', () => this.pauseSimulation());
        this.resetSimBtn.addEventListener('click', () => this.resetSimulation());
        this.prevStepBtn.addEventListener('click', () => this.previousStep());
        this.nextStepBtn.addEventListener('click', () => this.nextStep());
        this.autoPlayBtn.addEventListener('click', () => this.toggleAutoPlay());
        this.clearLogBtn.addEventListener('click', () => this.clearEventLog());
        
        // Modal controls
        this.helpBtn.addEventListener('click', () => this.openModal(this.helpModal));
        this.settingsBtn.addEventListener('click', () => this.openModal(this.settingsModal));
        this.saveSettingsBtn.addEventListener('click', () => this.saveSettings());
        
        // Modal close buttons
        document.querySelectorAll('.modal-close').forEach(btn => {
            btn.addEventListener('click', (e) => {
                const modal = e.target.closest('.modal');
                this.closeModal(modal);
            });
        });
        
        // Close modals when clicking outside
        document.querySelectorAll('.modal').forEach(modal => {
            modal.addEventListener('click', (e) => {
                if (e.target === modal) {
                    this.closeModal(modal);
                }
            });
        });
        
        // Settings inputs
        this.animationSpeedInput.addEventListener('input', (e) => {
            document.getElementById('speedValue').textContent = e.target.value + 'x';
        });
        
        // Keyboard shortcuts
        document.addEventListener('keydown', (e) => {
            if (e.target.tagName === 'INPUT' || e.target.tagName === 'SELECT') return;
            
            switch(e.key) {
                case ' ':
                    e.preventDefault();
                    if (this.currentSimulation) {
                        this.toggleAutoPlay();
                    }
                    break;
                case 'ArrowLeft':
                    e.preventDefault();
                    this.previousStep();
                    break;
                case 'ArrowRight':
                    e.preventDefault();
                    this.nextStep();
                    break;
                case 'r':
                    e.preventDefault();
                    this.resetSimulation();
                    break;
                case 'Escape':
                    this.closeAllModals();
                    break;
            }
        });
    }
    
    initializeUI() {
        this.updateStatus('Ready', 'ready');
        this.updateStepCounter();
        this.clearEventLog();
        this.loadSettings();
    }
    
    async startSimulation() {
        try {
            this.showLoading('Starting simulation...');
            
            const request = {
                numProcesses: parseInt(this.numProcessesInput.value),
                maxPagesPerProcess: parseInt(this.maxPagesInput.value),
                numFrames: parseInt(this.numFramesInput.value),
                tlbSize: parseInt(this.tlbSizeInput.value),
                algorithm: this.algorithmSelect.value,
                autoGenerate: true
            };
            
            const response = await this.apiCall('POST', '/simulate', request);
            
            if (response.success) {
                this.currentSimulation = response;
                this.currentStep = 0;
                this.updateStatus('Running', 'running');
                this.updateStatistics();
                this.renderCurrentStep();
                this.addEventLogEntry('info', 'Simulation Started', 'Virtual memory simulation has been started successfully');
                this.showToast('success', 'Simulation Started', 'The simulation is now running');
            } else {
                throw new Error(response.errorMessage || 'Failed to start simulation');
            }
            
        } catch (error) {
            console.error('Error starting simulation:', error);
            this.showToast('error', 'Simulation Error', error.message);
            this.addEventLogEntry('error', 'Simulation Error', error.message);
        } finally {
            this.hideLoading();
        }
    }
    
    pauseSimulation() {
        if (this.isAutoPlaying) {
            this.toggleAutoPlay();
        }
        this.updateStatus('Paused', 'paused');
        this.showToast('info', 'Simulation Paused', 'The simulation has been paused');
    }
    
    async resetSimulation() {
        try {
            await this.apiCall('POST', '/reset');
            this.currentSimulation = null;
            this.currentStep = 0;
            this.isAutoPlaying = false;
            if (this.autoPlayInterval) {
                clearInterval(this.autoPlayInterval);
                this.autoPlayInterval = null;
            }
            this.updateStatus('Ready', 'ready');
            this.updateStepCounter();
            this.clearEventLog();
            this.clearVisualization();
            this.resetStatistics();
            this.showToast('info', 'Simulation Reset', 'The simulation has been reset');
        } catch (error) {
            console.error('Error resetting simulation:', error);
            this.showToast('error', 'Reset Error', error.message);
        }
    }
    
    previousStep() {
        if (this.currentSimulation && this.currentStep > 0) {
            this.currentStep--;
            this.renderCurrentStep();
            this.updateStepCounter();
        }
    }
    
    nextStep() {
        if (this.currentSimulation && this.currentStep < this.currentSimulation.steps.length - 1) {
            this.currentStep++;
            this.renderCurrentStep();
            this.updateStepCounter();
        }
    }
    
    toggleAutoPlay() {
        if (!this.currentSimulation) return;
        
        this.isAutoPlaying = !this.isAutoPlaying;
        
        if (this.isAutoPlaying) {
            this.autoPlayBtn.innerHTML = '<i class="fas fa-pause"></i> Stop Auto Play';
            this.autoPlayBtn.classList.remove('btn-info');
            this.autoPlayBtn.classList.add('btn-warning');
            
            const speed = parseFloat(this.autoPlaySpeedInput.value) * 1000;
            this.autoPlayInterval = setInterval(() => {
                if (this.currentStep < this.currentSimulation.steps.length - 1) {
                    this.nextStep();
                } else {
                    this.toggleAutoPlay(); // Stop at end
                }
            }, speed);
        } else {
            this.autoPlayBtn.innerHTML = '<i class="fas fa-play"></i> Auto Play';
            this.autoPlayBtn.classList.remove('btn-warning');
            this.autoPlayBtn.classList.add('btn-info');
            
            if (this.autoPlayInterval) {
                clearInterval(this.autoPlayInterval);
                this.autoPlayInterval = null;
            }
        }
    }
    
    renderCurrentStep() {
        if (!this.currentSimulation || this.currentStep >= this.currentSimulation.steps.length) {
            return;
        }
        
        const step = this.currentSimulation.steps[this.currentStep];
        
        // Update physical memory visualization
        this.renderPhysicalMemory(step.physicalMemory);
        
        // Update TLB visualization
        this.renderTLB(step.tlb);
        
        // Update page tables
        this.renderPageTables(step.pageTables);
        
        // Add event log entry
        this.addEventLogEntry(step.event, `Step ${this.currentStep + 1}`, step.message);
        
        // Update statistics
        this.updateStatistics();
    }
    
    renderPhysicalMemory(physicalMemory) {
        this.physicalMemory.innerHTML = '';
        
        for (let i = 0; i < this.numFramesInput.value; i++) {
            const frame = document.createElement('div');
            frame.className = 'frame';
            frame.id = `frame-${i}`;
            
            const frameId = document.createElement('div');
            frameId.className = 'frame-id';
            frameId.textContent = `Frame ${i}`;
            
            const frameContent = document.createElement('div');
            frameContent.className = 'frame-content';
            
            if (physicalMemory && physicalMemory[i] !== undefined && physicalMemory[i] !== -1) {
                const processId = Math.floor(physicalMemory[i] / parseInt(this.maxPagesInput.value));
                const pageNum = physicalMemory[i] % parseInt(this.maxPagesInput.value);
                
                frameContent.textContent = `P${processId} Pg${pageNum}`;
                frame.classList.add('occupied');
            } else {
                frameContent.textContent = 'Free';
                frame.classList.add('free');
            }
            
            frame.appendChild(frameId);
            frame.appendChild(frameContent);
            this.physicalMemory.appendChild(frame);
        }
    }
    
    renderTLB(tlb) {
        this.tlb.innerHTML = '';
        
        for (let i = 0; i < parseInt(this.tlbSizeInput.value); i++) {
            const entry = document.createElement('div');
            entry.className = 'tlb-entry';
            entry.id = `tlb-${i}`;
            
            if (tlb && tlb[i] && tlb[i].valid) {
                entry.innerHTML = `
                    <div class="frame-id">Entry ${i}</div>
                    <div class="frame-content">
                        P${tlb[i].pid} Pg${tlb[i].pageno}<br>
                        → F${tlb[i].frameno}
                    </div>
                `;
                entry.classList.add('valid');
            } else {
                entry.innerHTML = `
                    <div class="frame-id">Entry ${i}</div>
                    <div class="frame-content">Empty</div>
                `;
                entry.classList.add('invalid');
            }
            
            this.tlb.appendChild(entry);
        }
    }
    
    renderPageTables(pageTables) {
        this.pageTables.innerHTML = '';
        
        for (let processId = 0; processId < parseInt(this.numProcessesInput.value); processId++) {
            const table = document.createElement('div');
            table.className = 'page-table';
            
            const header = document.createElement('div');
            header.className = 'page-table-header';
            header.textContent = `Process ${processId} Page Table`;
            
            const content = document.createElement('div');
            content.className = 'page-table-content';
            
            if (pageTables && pageTables[processId]) {
                for (let pageNum = 0; pageNum < parseInt(this.maxPagesInput.value); pageNum++) {
                    const entry = document.createElement('div');
                    entry.className = 'page-entry';
                    
                    const pageNumber = document.createElement('div');
                    pageNumber.className = 'page-number';
                    pageNumber.textContent = `Page ${pageNum}`;
                    
                    const frameNumber = document.createElement('div');
                    frameNumber.className = 'frame-number';
                    
                    if (pageTables[processId][pageNum] !== undefined) {
                        frameNumber.textContent = `Frame ${pageTables[processId][pageNum]}`;
                        frameNumber.classList.add('valid');
                    } else {
                        frameNumber.textContent = 'Not Mapped';
                    }
                    
                    entry.appendChild(pageNumber);
                    entry.appendChild(frameNumber);
                    content.appendChild(entry);
                }
            } else {
                // Show empty page table
                for (let pageNum = 0; pageNum < parseInt(this.maxPagesInput.value); pageNum++) {
                    const entry = document.createElement('div');
                    entry.className = 'page-entry';
                    
                    const pageNumber = document.createElement('div');
                    pageNumber.className = 'page-number';
                    pageNumber.textContent = `Page ${pageNum}`;
                    
                    const frameNumber = document.createElement('div');
                    frameNumber.className = 'frame-number';
                    frameNumber.textContent = 'Not Mapped';
                    
                    entry.appendChild(pageNumber);
                    entry.appendChild(frameNumber);
                    content.appendChild(entry);
                }
            }
            
            table.appendChild(header);
            table.appendChild(content);
            this.pageTables.appendChild(table);
        }
    }
    
    updateStatistics() {
        if (!this.currentSimulation) {
            this.resetStatistics();
            return;
        }
        
        this.totalPageFaults.textContent = this.currentSimulation.totalPageFaults;
        this.executionTime.textContent = this.currentSimulation.totalExecutionTime.toFixed(3) + 's';
        
        // Calculate hit ratio
        const totalRequests = this.currentSimulation.steps.filter(s => s.event === 'request').length;
        const hitRatio = totalRequests > 0 ? ((totalRequests - this.currentSimulation.totalPageFaults) / totalRequests * 100).toFixed(1) : 0;
        this.hitRatio.textContent = hitRatio + '%';
        
        // Calculate memory utilization
        const occupiedFrames = this.currentSimulation.steps[this.currentStep]?.physicalMemory?.filter(f => f !== -1).length || 0;
        const totalFrames = parseInt(this.numFramesInput.value);
        const utilization = totalFrames > 0 ? (occupiedFrames / totalFrames * 100).toFixed(1) : 0;
        this.memoryUtilization.textContent = utilization + '%';
    }
    
    resetStatistics() {
        this.totalPageFaults.textContent = '0';
        this.executionTime.textContent = '0.00s';
        this.hitRatio.textContent = '0%';
        this.memoryUtilization.textContent = '0%';
    }
    
    updateStatus(text, status) {
        this.statusText.textContent = text;
        this.statusIndicator.className = `status-indicator ${status}`;
        
        // Update button states
        const hasSimulation = this.currentSimulation !== null;
        this.startSimBtn.disabled = hasSimulation;
        this.pauseSimBtn.disabled = !hasSimulation;
        this.prevStepBtn.disabled = !hasSimulation || this.currentStep === 0;
        this.nextStepBtn.disabled = !hasSimulation || this.currentStep >= (this.currentSimulation?.steps.length - 1 || 0);
        this.autoPlayBtn.disabled = !hasSimulation;
    }
    
    updateStepCounter() {
        const totalSteps = this.currentSimulation?.steps.length || 0;
        this.stepCounter.textContent = `Step ${this.currentStep} of ${totalSteps}`;
    }
    
    addEventLogEntry(type, title, message) {
        if (!this.detailedLogsInput.checked && type === 'request') return;
        
        const entry = document.createElement('div');
        entry.className = 'log-entry';
        
        const timestamp = document.createElement('div');
        timestamp.className = 'log-timestamp';
        timestamp.textContent = new Date().toLocaleTimeString();
        
        const event = document.createElement('div');
        event.className = `log-event ${type}`;
        event.textContent = type;
        
        const logMessage = document.createElement('div');
        logMessage.className = 'log-message';
        logMessage.innerHTML = `<strong>${title}:</strong> ${message}`;
        
        entry.appendChild(timestamp);
        entry.appendChild(event);
        entry.appendChild(logMessage);
        
        this.eventLog.appendChild(entry);
        this.eventLog.scrollTop = this.eventLog.scrollHeight;
    }
    
    clearEventLog() {
        this.eventLog.innerHTML = '';
    }
    
    clearVisualization() {
        this.physicalMemory.innerHTML = '';
        this.tlb.innerHTML = '';
        this.pageTables.innerHTML = '';
    }
    
    // Modal management
    openModal(modal) {
        modal.classList.add('active');
        document.body.style.overflow = 'hidden';
    }
    
    closeModal(modal) {
        modal.classList.remove('active');
        document.body.style.overflow = '';
    }
    
    closeAllModals() {
        document.querySelectorAll('.modal').forEach(modal => {
            this.closeModal(modal);
        });
    }
    
    // Loading overlay
    showLoading(message = 'Loading...') {
        this.loadingOverlay.querySelector('p').textContent = message;
        this.loadingOverlay.classList.add('active');
    }
    
    hideLoading() {
        this.loadingOverlay.classList.remove('active');
    }
    
    // Toast notifications
    showToast(type, title, message) {
        const toast = document.createElement('div');
        toast.className = `toast ${type}`;
        
        const icons = {
            success: 'fas fa-check-circle',
            error: 'fas fa-exclamation-circle',
            warning: 'fas fa-exclamation-triangle',
            info: 'fas fa-info-circle'
        };
        
        toast.innerHTML = `
            <i class="toast-icon ${icons[type]}"></i>
            <div class="toast-content">
                <div class="toast-title">${title}</div>
                <div class="toast-message">${message}</div>
            </div>
            <button class="toast-close">&times;</button>
        `;
        
        toast.querySelector('.toast-close').addEventListener('click', () => {
            this.removeToast(toast);
        });
        
        this.toastContainer.appendChild(toast);
        
        // Auto remove after 5 seconds
        setTimeout(() => {
            this.removeToast(toast);
        }, 5000);
    }
    
    removeToast(toast) {
        if (toast && toast.parentNode) {
            toast.style.animation = 'slideInRight 0.3s ease-out reverse';
            setTimeout(() => {
                if (toast.parentNode) {
                    toast.parentNode.removeChild(toast);
                }
            }, 300);
        }
    }
    
    // Settings management
    loadSettings() {
        const defaultSettings = {
            animationSpeed: 1.0,
            autoPlaySpeed: 2.0,
            showAnimations: true,
            detailedLogs: true
        };
        
        try {
            const saved = localStorage.getItem('vm-simulator-settings');
            this.settings = saved ? { ...defaultSettings, ...JSON.parse(saved) } : defaultSettings;
        } catch (e) {
            this.settings = defaultSettings;
        }
        
        this.applySettings();
        return this.settings;
    }
    
    saveSettings() {
        this.settings = {
            animationSpeed: parseFloat(this.animationSpeedInput.value),
            autoPlaySpeed: parseFloat(this.autoPlaySpeedInput.value),
            showAnimations: this.showAnimationsInput.checked,
            detailedLogs: this.detailedLogsInput.checked
        };
        
        try {
            localStorage.setItem('vm-simulator-settings', JSON.stringify(this.settings));
            this.applySettings();
            this.closeModal(this.settingsModal);
            this.showToast('success', 'Settings Saved', 'Your preferences have been saved');
        } catch (e) {
            this.showToast('error', 'Settings Error', 'Failed to save settings');
        }
    }
    
    applySettings() {
        this.animationSpeedInput.value = this.settings.animationSpeed;
        document.getElementById('speedValue').textContent = this.settings.animationSpeed + 'x';
        this.autoPlaySpeedInput.value = this.settings.autoPlaySpeed;
        this.showAnimationsInput.checked = this.settings.showAnimations;
        this.detailedLogsInput.checked = this.settings.detailedLogs;
    }
    
    // API communication
    async apiCall(method, endpoint, data = null) {
        const url = this.apiBase + endpoint;
        const options = {
            method,
            headers: {
                'Content-Type': 'application/json',
            }
        };
        
        if (data) {
            options.body = JSON.stringify(data);
        }
        
        try {
            const response = await fetch(url, options);
            
            if (!response.ok) {
                throw new Error(`HTTP ${response.status}: ${response.statusText}`);
            }
            
            const result = await response.json();
            return result;
        } catch (error) {
            console.error('API call failed:', error);
            throw new Error(`API Error: ${error.message}`);
        }
    }
}

// Initialize the application when the DOM is loaded
document.addEventListener('DOMContentLoaded', () => {
    window.vmSimulator = new VirtualMemorySimulator();
    
    // Show welcome message
    setTimeout(() => {
        window.vmSimulator.showToast('info', 'Welcome!', 'Virtual Memory Simulator is ready. Configure your parameters and start simulating!');
    }, 1000);
});
