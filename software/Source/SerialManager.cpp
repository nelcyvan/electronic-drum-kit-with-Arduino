#include "SerialManager.h"

#include <algorithm>
#include <array>
#include <cstring>

namespace
{
constexpr int kMaxComPortsToScan = 32;

std::string toWindowsComPath(const std::string& portName)
{
    return "\\\\.\\" + portName;
}

std::string lastErrorToString(DWORD errorCode)
{
    LPSTR buffer = nullptr;
    const auto size = FormatMessageA(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM
                                         | FORMAT_MESSAGE_IGNORE_INSERTS,
                                     nullptr,
                                     errorCode,
                                     MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                                     reinterpret_cast<LPSTR>(&buffer),
                                     0,
                                     nullptr);

    if (size == 0 || buffer == nullptr)
        return "Erro do Windows " + std::to_string(errorCode);

    std::string message(buffer, size);
    LocalFree(buffer);

    while (!message.empty() && (message.back() == '\r' || message.back() == '\n'))
        message.pop_back();

    return message;
}
}

SerialManager::SerialManager() = default;

SerialManager::~SerialManager()
{
    disconnect();
}

std::vector<std::string> SerialManager::listAvailablePorts() const
{
    std::vector<std::string> available;

    for (int i = 1; i <= kMaxComPortsToScan; ++i)
    {
        const std::string portName = "COM" + std::to_string(i);
        const auto devicePath = toWindowsComPath(portName);
        HANDLE testHandle = CreateFileA(devicePath.c_str(),
                                        GENERIC_READ | GENERIC_WRITE,
                                        0,
                                        nullptr,
                                        OPEN_EXISTING,
                                        FILE_ATTRIBUTE_NORMAL,
                                        nullptr);

        if (testHandle != INVALID_HANDLE_VALUE)
        {
            available.push_back(portName);
            CloseHandle(testHandle);
            continue;
        }

        const auto error = GetLastError();
        if (error == ERROR_ACCESS_DENIED)
        {
            // The port exists but is busy (e.g. Arduino IDE monitor).
            available.push_back(portName);
        }
    }

    return available;
}

bool SerialManager::connect(const std::string& portName,
                            unsigned int baudRate,
                            LineCallback lineCallback,
                            StatusCallback statusCallback)
{
    disconnect();

    {
        std::lock_guard<std::mutex> lock(stateMutex);
        onLineReceived = std::move(lineCallback);
        onStatusChanged = std::move(statusCallback);

        const auto devicePath = toWindowsComPath(portName);
        serialHandle = CreateFileA(devicePath.c_str(),
                                   GENERIC_READ | GENERIC_WRITE,
                                   0,
                                   nullptr,
                                   OPEN_EXISTING,
                                   FILE_ATTRIBUTE_NORMAL,
                                   nullptr);

        if (serialHandle == INVALID_HANDLE_VALUE)
        {
            notifyStatus("Falha ao abrir " + portName + ": "
                         + lastErrorToString(GetLastError()));
            return false;
        }

        DCB dcbSerialParams {};
        dcbSerialParams.DCBlength = sizeof(dcbSerialParams);
        if (!GetCommState(serialHandle, &dcbSerialParams))
        {
            notifyStatus("Falha ao ler configuracao serial: "
                         + lastErrorToString(GetLastError()));
            CloseHandle(serialHandle);
            serialHandle = INVALID_HANDLE_VALUE;
            return false;
        }

        dcbSerialParams.BaudRate = baudRate;
        dcbSerialParams.ByteSize = 8;
        dcbSerialParams.StopBits = ONESTOPBIT;
        dcbSerialParams.Parity = NOPARITY;

        if (!SetCommState(serialHandle, &dcbSerialParams))
        {
            notifyStatus("Falha ao configurar serial: " + lastErrorToString(GetLastError()));
            CloseHandle(serialHandle);
            serialHandle = INVALID_HANDLE_VALUE;
            return false;
        }

        COMMTIMEOUTS timeouts {};
        timeouts.ReadIntervalTimeout = 50;
        timeouts.ReadTotalTimeoutConstant = 50;
        timeouts.ReadTotalTimeoutMultiplier = 5;
        timeouts.WriteTotalTimeoutConstant = 50;
        timeouts.WriteTotalTimeoutMultiplier = 5;

        if (!SetCommTimeouts(serialHandle, &timeouts))
        {
            notifyStatus("Falha ao configurar timeout serial: "
                         + lastErrorToString(GetLastError()));
            CloseHandle(serialHandle);
            serialHandle = INVALID_HANDLE_VALUE;
            return false;
        }
    }

    connected.store(true);
    readerThread = std::make_unique<std::thread>(&SerialManager::readLoop, this);
    notifyStatus("Conectado em " + portName + " @ " + std::to_string(baudRate));
    return true;
}

void SerialManager::disconnect()
{
    if (!connected.exchange(false))
        return;

    {
        std::lock_guard<std::mutex> lock(stateMutex);
        if (serialHandle != INVALID_HANDLE_VALUE)
        {
            CancelIoEx(serialHandle, nullptr);
        }
    }

    if (readerThread && readerThread->joinable())
        readerThread->join();

    readerThread.reset();

    {
        std::lock_guard<std::mutex> lock(stateMutex);
        if (serialHandle != INVALID_HANDLE_VALUE)
        {
            CloseHandle(serialHandle);
            serialHandle = INVALID_HANDLE_VALUE;
        }
    }

    notifyStatus("Desconectado.");
}

bool SerialManager::isConnected() const
{
    return connected.load();
}

void SerialManager::readLoop()
{
    std::string currentLine;
    currentLine.reserve(128);

    while (connected.load())
    {
        char c = '\0';
        DWORD bytesRead = 0;
        bool readOk = false;

        {
            std::lock_guard<std::mutex> lock(stateMutex);
            if (serialHandle == INVALID_HANDLE_VALUE)
                break;

            readOk = ReadFile(serialHandle, &c, 1, &bytesRead, nullptr) != 0;
        }

        if (!readOk)
        {
            const auto error = GetLastError();
            if (error == ERROR_OPERATION_ABORTED && !connected.load())
                break;

            notifyStatus("Erro na leitura serial: " + lastErrorToString(error));
            break;
        }

        if (bytesRead == 0)
            continue;

        if (c == '\n')
        {
            currentLine.erase(std::remove(currentLine.begin(), currentLine.end(), '\r'),
                              currentLine.end());
            if (!currentLine.empty() && onLineReceived)
                onLineReceived(currentLine);
            currentLine.clear();
        }
        else
        {
            currentLine.push_back(c);
        }
    }

    connected.store(false);
}

void SerialManager::notifyStatus(const std::string& status) const
{
    if (onStatusChanged)
        onStatusChanged(status);
}
