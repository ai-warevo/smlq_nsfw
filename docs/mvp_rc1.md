# MVP RC 1 — Photo, Voice, Web

## Goal

The bot can generate photos, send voice messages, and analyze web content. Expansion of media capabilities.

## Scope

- Character photo generation via ComfyUI
- Voice message synthesis via TTS
- Public content analysis (RSS, news, public pages)
- HTTP clients for external services

## Modules

### ComfyUI Client
- HTTP client to ComfyUI API
- Character portrait generation
- Image generation for datasets
- Utility images
- Workflows for different generation types
- Error handling, retry, timeout

### TTS Client
- HTTP client to TTS engine
- Speech synthesis from text
- Russian language support
- Engine selection: Coqui, Piper, XTTS?
- Caching frequently used phrases

### Web Scraper
- RSS feed parsing
- News reading
- Public page analysis
- Extracting interesting content for discussion
- Filtering out irrelevant content

### External Services Integration
- LLM Client (text + embeddings) — from alpha2
- ComfyUI Client (photos) — new module
- TTS Client (voice) — new module
- All are separate HTTP services, accessed via HTTP

## Questions for AI

- Which TTS engine to choose? Quality vs speed vs language support.
- How to organize workflows for ComfyUI?
- How often to scrape web content?
- How to filter out irrelevant content?
- How to cache TTS to save resources?
- How to balance photo generation (not spammy but varied)?

## Success Criteria

- [ ] Bot generates photos and sends them to chat
- [ ] Bot sends voice messages
- [ ] Bot analyzes web content and can discuss it
- [ ] LLM, ComfyUI, TTS run stably
- [ ] External service errors are handled gracefully
- [ ] Photo generation does not overload resources
