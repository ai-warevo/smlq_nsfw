# MVP Beta 1 — Memory + Search

## Goal

The bot remembers past conversations between sessions and can search information in history. Transition from stateless to stateful behavior.

## Scope

- Saving conversation history and facts about the user
- Importing historical data from Telegram
- Semantic search through history
- Personalized context for prompts

## Modules

### Memory
- Storing conversation history
- Storing facts about the user (facts store)
- Database: SQLite by default
- CRUD operations: add, read, update, delete
- Sliding window or TTL for old records

### Metrics (Observability extension from alpha1)
- New counters: memory operations (save/read/delete), SQLite errors
- New histograms: memory search time, LLM generation time (alpha2)
- Integration with existing prometheus-cpp infrastructure from alpha1

### Historical Ingestion
- Import history from Telegram JSON export
- Parsing messages, extracting facts
- Generating embeddings for historical data
- Incremental import (do not rewrite everything)

### Semantic Router
- Search for similar historical dialogues
- Vector comparison (cosine similarity)
- Embedding generation via llama.cpp
- Ranking results by relevance

### Search
- Global search — search across all chats and messages
- Search in-chat — search messages in a specific chat
- `searchMessages`, `searchChats`, `searchPublicChats`
- `searchChatMessages`, `getMessage`, `getChatHistory`

### Prompt Builder
- Adding relevant history to the prompt
- Semantic context — similar dialogues from the past
- Balance: context should not overload the prompt

## Questions for AI

- How to store memory: SQLite with vector module vs PostgreSQL + pgvector?
- How to generate embeddings for historical data efficiently?
- How to balance context in prompts (not overload, but provide enough)?
- How often to update embeddings?
- How to organize incremental ingestion?

## Success Criteria

- [ ] Bot saves conversation history
- [ ] History is persisted across sessions (after restart)
- [ ] Bot can find similar dialogues from the past
- [ ] Bot uses history for personalized replies
- [ ] Import from Telegram JSON works
- [ ] History search returns relevant results
