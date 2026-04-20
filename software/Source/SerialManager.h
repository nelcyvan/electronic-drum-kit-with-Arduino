#pragma once

#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include <windows.h>

class SerialManager
{
public:
    using LineCallback = std::function<void(const std::string&)>;
    using StatusCallback = std::function<void(const std::string&)>;

    SerialManager();
    ~SerialManager();

    std::vector<std::string> listAvailablePorts() const;

    bool connect(const std::string& portName,
                 unsigned int baudRate,
                 LineCallback onLineReceived,
                 StatusCallback onStatusChanged);

    void disconnect();
    bool isConnected() const;

private:
    void readLoop();
    void notifyStatus(const std::string& status) const;

    mutable std::mutex stateMutex;
    HANDLE serialHandle { INVALID_HANDLE_VALUE };
    std::unique_ptr<std::thread> readerThread;

    std::atomic<bool> connected { false };
    LineCallback onLineReceived;
    StatusCallback onStatusChanged;
};
