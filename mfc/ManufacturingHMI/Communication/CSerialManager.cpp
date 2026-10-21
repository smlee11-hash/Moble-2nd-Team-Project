#include "pch.h"
#include "CSerialManager.h"
#include <algorithm>

CJsonLinesFramer::CJsonLinesFramer(size_t maxLineBytes)
    : m_limit((std::max)(size_t(1), (std::min)(maxLineBytes, size_t(1024 * 1024)))) {}

SerialFrames CJsonLinesFramer::Append(const char* bytes, size_t count)
{
    SerialFrames output;
    if (bytes == nullptr || count == 0) return output;
    for (size_t i = 0; i < count; ++i)
    {
        const char next = bytes[i];
        if (m_discardUntilNewline)
        {
            if (next == '\n') m_discardUntilNewline = false;
            continue;
        }
        if (next == '\n')
        {
            if (!m_buffer.empty() && m_buffer.back() == '\r') m_buffer.pop_back();
            if (!m_buffer.empty())
            {
                if (output.lines.size() < 256) output.lines.push_back(m_buffer);
                else ++output.droppedLines;
            }
            m_buffer.clear();
            continue;
        }
        if (m_buffer.size() >= m_limit)
        {
            ++output.oversizedLines;
            m_buffer.clear();
            m_discardUntilNewline = true;
            continue;
        }
        m_buffer.push_back(next);
    }
    return output;
}

void CJsonLinesFramer::Reset() { m_buffer.clear(); m_discardUntilNewline = false; }
size_t CJsonLinesFramer::BufferedBytes() const { return m_buffer.size(); }

bool CSerialManager::Connect(const CString&, unsigned)
{
    m_lastError = L"실제 Serial 전송 미구현 · 현재는 가상 시연만 지원";
    return false;
}
void CSerialManager::Disconnect() { m_framer.Reset(); }
bool CSerialManager::IsConnected() const { return false; }
bool CSerialManager::SendLine(const CString&)
{
    m_lastError = L"실제 COM 연결·전송 없음 · ACK/STATUS 규격 합의 후 구현 필요";
    return false;
}
const CString& CSerialManager::LastError() const { return m_lastError; }
SerialFrames CSerialManager::FrameReceivedBytes(const char* bytes, size_t count)
{
    auto frames = m_framer.Append(bytes, count);
    m_framingErrors += frames.oversizedLines + frames.droppedLines;
    if (frames.oversizedLines || frames.droppedLines)
        m_lastError = L"수신 프레임 길이 또는 1회 처리 개수 제한 초과 · 해당 프레임 폐기";
    return frames;
}
size_t CSerialManager::FramingErrorCount() const { return m_framingErrors; }
size_t CSerialManager::ParsingErrorCount() const
{
    // No JSON parser exists yet; this is not a claim that received JSON is valid.
    return 0;
}
