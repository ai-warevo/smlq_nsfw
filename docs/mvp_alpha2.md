# MVP Alpha 2 — LLM

## Goal

The bot replies meaningfully via a local LLM (Qwen3-VL-8B). Instead of echo — generating replies based on message context.

## Scope

- Integration with local LLM via llama.cpp API
- Collecting a basic prompt from message context
- Telegram Channel: text sending, typing status, delays (extended from alpha1)

## Modules

### LLM Client
- HTTP client to llama.cpp API (port 6969)
- Text generation
- Embedding generation
- Error handling, timeouts, retry

### Prompt Builder
- Collecting a basic prompt: user message + minimal context
- Formatting the request for llama.cpp
- Extracting the response from raw LLM output

### Brain
- Subscribe to `MessageReceivedEvent`
- Collect prompt via Prompt Builder
- Send `GenerateReplyRequest` to LLM Client
- Process `GenerateReplyResponse`
- Publish `SendMessageCommand` with the reply

### Telegram Channel
- Send text via TDLib
- Send typing status via `sendChatTyping`
- Manage delays

## Questions for AI

- How to build an effective prompt for a character without overloading?
- How to handle LLM errors (timeout, unavailability)?
- What response format from LLM to extract (JSON, plain text)?
- How to manage concurrency (multiple chats simultaneously)?

## Success Criteria

- [ ] Bot connects to local LLM
- [ ] Bot replies meaningfully via LLM
- [ ] Bot runs stably over long periods
- [ ] LLM errors are handled gracefully
