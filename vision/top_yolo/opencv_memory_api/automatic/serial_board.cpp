#define NOMINMAX
#include <Windows.h>
#include "serial_board.h"
#include <stdexcept>
#include <sstream>

struct SerialBoard::Impl {
    HANDLE handle = INVALID_HANDLE_VALUE;
    std::string partial;
    ~Impl() { if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle); }
};
SerialBoard::SerialBoard(const std::wstring& port, unsigned long baud) : impl_(std::make_unique<Impl>()) {
    if (port.size() < 4 || port.substr(0,3) != L"COM" || port.find_first_not_of(L"0123456789",3) != std::wstring::npos)
        throw std::runtime_error("Configure serial_port as COM number");
    impl_->handle = CreateFileW((L"\\\\.\\" + port).c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    if (impl_->handle == INVALID_HANDLE_VALUE) throw std::runtime_error("Cannot open Arduino serial port");
    DCB dcb{}; dcb.DCBlength = sizeof(dcb);
    if (!GetCommState(impl_->handle, &dcb)) throw std::runtime_error("Cannot read serial settings");
    dcb.BaudRate = baud; dcb.ByteSize = 8; dcb.Parity = NOPARITY; dcb.StopBits = ONESTOPBIT;
    dcb.fBinary = TRUE; dcb.fParity = FALSE; dcb.fOutxCtsFlow = FALSE; dcb.fOutxDsrFlow = FALSE;
    dcb.fDtrControl = DTR_CONTROL_DISABLE; dcb.fRtsControl = RTS_CONTROL_DISABLE;
    dcb.fOutX = FALSE; dcb.fInX = FALSE; dcb.fDsrSensitivity = FALSE; dcb.fAbortOnError = FALSE;
    if (!SetCommState(impl_->handle, &dcb)) throw std::runtime_error("Cannot configure serial port");
    COMMTIMEOUTS timeout{}; timeout.ReadIntervalTimeout = MAXDWORD; timeout.WriteTotalTimeoutConstant = 1000;
    if (!SetCommTimeouts(impl_->handle, &timeout)) throw std::runtime_error("Cannot set serial timeouts");
}
SerialBoard::~SerialBoard() = default;
std::vector<Signal> SerialBoard::poll() {
    char buffer[512]; DWORD count = 0;
    if (!ReadFile(impl_->handle, buffer, sizeof(buffer), &count, nullptr)) throw std::runtime_error("Arduino read failed");
    impl_->partial.append(buffer, count);
    if (impl_->partial.size() > 4096) throw std::runtime_error("Arduino line buffer overflow");
    std::vector<Signal> events;
    size_t end;
    while ((end = impl_->partial.find('\n')) != std::string::npos) {
        auto line = impl_->partial.substr(0, end); impl_->partial.erase(0, end + 1);
        std::istringstream words(line); std::string kind, id, extra;
        if (!(words >> kind >> id) || (words >> extra)) continue;
        if (kind == "DETECTED") events.push_back({SignalKind::Detected, id});
        else if (kind == "STOPPED") events.push_back({SignalKind::Stopped, id});
        else if (kind == "CLEAR") events.push_back({SignalKind::Clear, id});
    }
    return events;
}
void SerialBoard::command(const std::string& line) {
    const auto bytes = line + "\n"; DWORD sent = 0;
    if (!WriteFile(impl_->handle, bytes.data(), static_cast<DWORD>(bytes.size()), &sent, nullptr) || sent != bytes.size())
        throw std::runtime_error("Arduino command write failed");
}
