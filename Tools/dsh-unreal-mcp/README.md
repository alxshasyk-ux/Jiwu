# Unreal Engine 5.9 MCP connection

Connects this DSH profile to the Unreal Engine 5.9 editor's built-in Model Context Protocol server.

- Endpoint: `http://127.0.0.1:8000/mcp`
- Server name: `unreal`
- Tools appear as `mcp__unreal__<tool>` (for example `mcp__unreal__list_toolsets`, `mcp__unreal__call_tool`).

The Unreal Editor must be running with the experimental **Model Context Protocol** plugin (Unreal MCP) enabled and its server listening on `127.0.0.1:8000`. When the editor is closed, calls fail and the client reconnects automatically after the editor starts again.
