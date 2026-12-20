#ifndef PRESS_TO_TALK_MCP_TOOL_H
#define PRESS_TO_TALK_MCP_TOOL_H

#include "mcp_server.h"
#include "settings.h"

// Declare the PressToTalkMcpTool type.
class PressToTalkMcpTool {
private:
    bool press_to_talk_enabled_;

public:
    PressToTalkMcpTool();

    // Call Initialize.
    void Initialize();

    // Call IsPressToTalkEnabled.
    bool IsPressToTalkEnabled() const;

private:
    // Call HandleSetPressToTalk.
    ToolResult HandleSetPressToTalk(const PropertyList& properties);

    // Call SetPressToTalkEnabled.
    void SetPressToTalkEnabled(bool enabled);
};

#endif  // PRESS_TO_TALK_MCP_TOOL_H
