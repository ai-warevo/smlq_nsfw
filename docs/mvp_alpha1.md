# MVP Alpha 1 — Auth + Echo Bot

## Goal

The bot connects to Telegram, authenticates, and can reply with the same text it receives. A basic echo bot — the first working step.

## Scope

- Direct messages from other users only
- The bot does not reply to itself (outgoing message filter)
- The bot ignores old messages (startup backlog)
- The bot does not enter an infinite self-reply loop

## Modules

### Telegram Channel
- TDLib connection
- Authentication (QR / phone / 2FA)
- Event loop — receiving updates
- Filters: ignore own messages, ignore old messages, DMs only
- Content extraction: text, voice messages, photos
- Sending text messages (for echo)
- `sendChatTyping` — sending typing status

### Event Bus
- Basic pub/sub infrastructure
- `MessageReceivedEvent` — Channel publishes on incoming message
- `SendMessageCommand` — Brain publishes a send command

### shared/events
- Event type definitions: `MessageReceivedEvent`, `SendMessageCommand`

### shared/protocols
- Interfaces: `IChannel`, `IExternalService`

### Presence Simulator
- Typing status — show "typing..." before sending
- Reading delays — random pause 1.5–3s before reply
- Dynamic pauses — pause depends on response length

### Observability
- **Logging**: structured JSON logging (spdlog + nlohmann/json)
  - Level, module, timestamp, trace_id, context
  - Channel: incoming/outgoing, filters, TDLib errors
  - Auth: auth stages, errors, QR codes
  - Brain: incoming events, outgoing commands
  - Presence: timing delays, typing events
- **Trace IDs**: unique ID per message, propagates through Event Bus
  - Each MessageReceivedEvent gets a trace_id
  - All logs for one message collected by trace_id
  - Format: short hex (16 chars)
- **Error tracking**: structured errors with code and context
  - Error code (CHANNEL_AUTH_FAIL, CHANNEL_CONNECTION_FAIL, etc.)
  - Context: chat_id, message_id, user_id
  - Stack trace for critical errors
- **Health check**: simple status endpoint (HTTP or console)
  - Uptime, last_message_time, active_chats count
- **Metrics**: counters, histograms, gauges via prometheus-cpp
  - Uptime, Channel errors
  - Counters: incoming/outgoing, successful/failed
  - Timings: response latency (Channel → Brain → Channel)

### Brain (stub)
- Echo logic: receive text → return the same text
- Placeholder for future LLM integration

## Questions for AI

- What is the best way to organize the auth flow in TDLib? QR vs phone vs 2FA — priority?
- Which message filters are required at the start?
- How to prevent self-replies (loop detection)?
- How to handle the startup backlog of messages?
- What structure should the Event Bus have for MVP?

## Success Criteria

- [ ] Bot authenticates (QR / phone / 2FA)
- [ ] Session is persisted across restarts
- [ ] Incoming messages from the owner are processed
- [ ] Outgoing messages are ignored (no self-replies)
- [ ] Old messages are ignored
- [ ] Bot replies with the same text (echo)
- [ ] Typing status is shown before reply
- [ ] Pauses before replies are natural (1.5–3s)
- [ ] Bot runs stably, does not crash
