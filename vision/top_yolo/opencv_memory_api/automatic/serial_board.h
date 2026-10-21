#pragma once
#include "inspection_controller.h"
#include <memory>

// 제안 프로토콜 어댑터. 실제 Arduino 규격 확정 시 이 클래스만 변경한다.
class SerialBoard {
public:
    SerialBoard(const std::wstring& port, unsigned long baud);
    ~SerialBoard();
    std::vector<Signal> poll();
    void command(const std::string& line);
    SerialBoard(const SerialBoard&) = delete;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
