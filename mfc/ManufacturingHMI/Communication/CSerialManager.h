#pragma once
#include <afxstr.h>
#include <string>
#include <vector>

struct SerialFrames
{
    // Raw UTF-8 JSON candidates only. Framing does not validate JSON or its schema.
    std::vector<std::string> lines;
    size_t oversizedLines = 0;
    size_t droppedLines = 0;
};

// Bounded JSON Lines framing, independent of COM I/O and the agreed wire schema.
class CJsonLinesFramer
{
public:
    explicit CJsonLinesFramer(size_t maxLineBytes = 8192);
    SerialFrames Append(const char* bytes, size_t count);
    void Reset();
    size_t BufferedBytes() const;

private:
    size_t m_limit;
    std::string m_buffer;
    bool m_discardUntilNewline = false;
};

// Extension seam only. Native COM I/O and schema parser are intentionally not
// connected until port ownership, message fields, timeout and MCU rules agree.
class CSerialManager
{
public:
    bool Connect(const CString& port, unsigned baudRate);
    void Disconnect();
    bool IsConnected() const;
    bool SendLine(const CString& json);
    const CString& LastError() const;
    SerialFrames FrameReceivedBytes(const char* bytes, size_t count);
    size_t FramingErrorCount() const;
    size_t ParsingErrorCount() const;

private:
    CJsonLinesFramer m_framer;
    CString m_lastError;
    size_t m_framingErrors = 0;
};
