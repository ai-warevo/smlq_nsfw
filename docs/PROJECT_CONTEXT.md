# smlq_sfw Project Context

> Document for the project: architecture, modules, roadmap, and open questions before development starts.

---

## 1. Project Essence

**Virtual Wife** — an AI character (Samantha Lambarquni) that:

- **Communicates like a human** — responds thoughtfully, simulates pauses, shows "typing" status, conducts natural dialogue.
- **Generates photos** of herself and sends them into chat on request or on a schedule.
- **Remembers context** — conversation history, facts about the user, past discussions.
- **Takes initiative** — writes first, asks how things are, shares thoughts.
- **Analyzes public pages and news** — reads content, follows topics, can discuss them.
- **Searches the web** — looks up information on request or independently on interesting topics.
- **Speaks in her own style** — communication manner is copied from the owner's real conversations (digital twin).
- **Generates voice messages** — TTS speech synthesis from text.

**Trigger word for AI models:** `smlq_sfw`

---

## 2. Bounded Contexts

The system is divided into four bounded contexts. Each context is a **separate responsibility** with its own events, interfaces, and lifecycle. At MVP stage all contexts run in **one binary**; at scaling stage each becomes a **separate Docker container** connected via `HTTPBus`.

### 2.1. Channel Context

Adapters to messaging platforms.

| Component | Description |
|---|---|
| Telegram Channel | TDLib userbot, event loop, message filters, presence simulation |
| Discord Channel | (future) Discord gateway adapter |

**Publishes:** `MessageReceivedEvent`

**Subscribes:** `SendMessageCommand`

#### Telegram Channel Capabilities

All operations go through TDLib. Organized by MVP phase.

**MVP 1 — Basic communication:**

| Capability | TDLib function | Direction |
|---|---|---|
| Auth (QR / phone / 2FA) | `setAuthenticationToken` | In |
| Session persistence | `saveDatabaseKeys`, `openDatabase` | In/Out |
| Send text message | `sendMessage` | Out |
| Send photo | `uploadFile` → `sendMessage` | Out |
| Send voice message | `uploadFile` → `sendMessage` | Out |
| Receive messages | `messageUpdated` / `newMessage` | In |
| Ignore outgoing messages | filter `messageSenderUser == myId` | In |
| Ignore old messages | filter timestamp < now − 10s | In |
| Private chats only | filter `chat type == private` | In |
| Extract content | text, voice, photo from message | In |
| Typing status | `sendChatTyping` | Out |
| Reading delays | random pause before reply | Out |

**MVP 4 — Search:**

| Capability | TDLib function | Direction |
|---|---|---|
| Global search | `searchMessages` / `searchChats` | Out |
| Search by username | `searchPublicChats` | Out |
| Search by phone number | `searchUsers` | Out |
| Search messages in chat | `searchChatMessages` | Out |
| Get chat list | `getChats` | Out |
| Get chat history | `getChatHistory` | Out |
| Get message by ID | `getMessage` | Out |

**MVP 5 — User & relationship management:**

| Capability | TDLib function | Direction |
|---|---|---|
| Get user info | `getUser` | Out |
| Get chat info | `getChat` | Out |
| Add friend | `addContact` / `importContact` | Out |
| Remove friend | `deleteContact` | Out |
| Block user | `blockUser` | Out |
| Unblock user | `unblockUser` | Out |
| Get blocked list | `getBlockedUsers` | Out |
| Get friend list | `getContacts` | Out |

**MVP 5 — Group & channel management:**

| Capability | TDLib function | Direction |
|---|---|---|
| Join group | `joinChat` | Out |
| Leave group | `leaveChat` | Out |
| Subscribe to channel | `joinChat` (channel type) | Out |
| Unsubscribe from channel | `leaveChat` | Out |
| Create group | `createSupergroup` | Out |
| Create channel | `createChannel` | Out |
| Get group members | `getChatMembers` | Out |
| Read public channel | `getChat` + `searchChatMessages` | Out |

**MVP 5 — Privacy & moderation:**

| Capability | TDLib function | Direction |
|---|---|---|
| Mute user (in group) | `editChatMember` (restrict) | Out |
| Unmute user | `editChatMember` (unrestrict) | Out |
| Pin message | `pinChatMessage` | Out |
| Delete message | `deleteMessages` | Out |
| Edit own message | `editMessageText` | Out |
| Reply to message | `sendMessage` (reply_to_message_id) | Out |
| Forward message | `forwardMessages` | Out |

**MVP 6 — Media & profile:**

| Capability | TDLib function | Direction |
|---|---|---|
| Download file | `getFile` | In |
| Upload file | `uploadFile` | Out |
| Set username | `changeUsername` | Out |
| Set bio / description | `setChatDescription` | Out |
| Set profile photo | `setProfilePhoto` | Out |
| Get profile photo | `getUserProfilePhotos` | Out |

### 2.2. Brain Context

Core intelligence: personality, memory, mood, proactive behavior, prompt assembly, semantic search.

| Component | Description |
|---|---|
| Personality | System prompt, communication style, digital twin |
| Memory | Short-term (conversation history) + long-term (facts), vector search |
| Mood Engine | Emotional state: mood, emotions, energy level |
| Proactive Engine | Initiative: timers, triggers, schedule |
| Prompt Builder | Assembles full prompt for LLM from all context sources |
| Semantic Router | Searches similar historical dialogues via embeddings |

**Publishes:** `GenerateMessageRequest`, `SendMessageCommand`
**Subscribes:** `MessageReceivedEvent`

### 2.3. External Services Context

Thin HTTP adapters to external AI services.

| Component | Description |
|---|---|
| LLM Client | llama.cpp API: text generation + embeddings |
| ComfyUI Client | Photo generation: portrait, dataset, utility images |
| TTS Client | Voice message synthesis |

### 2.4. Infrastructure Context

Shared infrastructure used by all contexts.

| Component | Description |
|---|---|
| Event Bus | Typed pub/sub, zero-copy in-process (`InProcessBus`), relay-based inter-process (`HTTPBus`) |
| Async Lib | C++23 coroutines: `Task`, `ThreadPool`, `CancellationToken`, `when_all/when_any` |
| HTTP Client | Async HTTP requests to external services |
| Transport Layer | `InProcessBus` (MVP) → `HTTPBus` (scaling), same events, different transport |

### 2.5. Event Naming Convention

Every event type has a postfix that declares its semantics:

| Postfix | Semantics | Examples |
|---|---|---|
| `Event` | a fact that already happened (fire-and-forget) | `MessageReceivedEvent`, `ProactiveIntentEvent` |
| `Request` | an action requested, expects a response | `GenerateReplyRequest`, `GenerateEmbeddingRequest`, `GeneratePhotoRequest` |
| `Response` | answer to a Request | `GenerateReplyResponse`, `GenerateEmbeddingResponse`, `GeneratePhotoResponse` |
| `Command` | an order to execute (fire-and-forget) | `SendMessageCommand` |

**Request/Response pairing:** `GenerateReplyRequest` → `GenerateReplyResponse`. Brain publishes a Request, LLM Client processes it and publishes the Response.

**Command routing:** namespace-based on the bus. Each Channel subscribes to its own topic — `channel.telegram` for Telegram Channel, `channel.discord` for Discord. Commands for other channels never reach a Channel, no if-checks needed.

---

## 3. System Architecture

### 3.1. Event Flow

```
Telegram Channel ──MessageReceivedEvent──→ Event Bus ──MessageReceivedEvent──→ Brain
                                                                      │
                                                              Prompt Builder
                                                                      │
                                                              LLM Client (HTTP)
                                                                      │
                                                              GenerateReplyResponse
                                                                      │
Event Bus ←──SendMessageCommand── Channels ←── SendMessageCommand ── Brain
```

### 3.2. Scaling Path

**Phase 1 — MVP (one binary):**

```
┌─────────────────────────────────────┐
│       smlq_sfw (one process)        │
│                                     │
│  ┌──────────┐  ┌──────────┐        │
│  │ Channels │  │   Brain  │        │
│  └──────────┘  └──────────┘        │
│         ───── InProcessBus ─────    │
│  ┌──────────────────────────┐       │
│  │ External Services Clients│       │
│  └──────────────────────────┘       │
└─────────────────────────────────────┘
         │ HTTP
    ┌────┴────┐
    │ External│
    │ Services│
    └─────────┘
```

**Phase 2 — Scaling (separate containers):**

```
┌──────────────┐    ┌──────────────┐    ┌──────────────┐
│ telegram-    │    │   brain      │    │ external-    │
│ channel      │    │              │    │ services     │
│              │    │              │    │              │
│ InProcessBus │    │ InProcessBus │    │ InProcessBus │
└──────┬───────┘    └──────┬───────┘    └──────┬───────┘
       │                   │                   │
       └─────────┬─────────┘───────────────────┘
                 │
          ┌──────▼───────┐
          │ HTTPBus      │
          │ relay server │
          └──────┬───────┘
                 │
          ┌──────▼───────┐
          │ External     │
          │ Services     │
          └──────────────┘
```

**Key principle:** events and interfaces never change. Only the transport layer switches from `InProcessBus` to `HTTPBus`. No domain code rewrite.

### 3.3. Monorepo Structure

```
smlq_sfw/
├── CMakeLists.txt              # workspace root, FetchContent for tpl + tobus
├── CMakePresets.json
├── docker-compose.yml
├── docs/
├── reference/                  # outdated reference code (do NOT use as starting point)
│   └── tdlib-stub/             # TDLib example from official lib — auth flow, coroutines
├── shared/                     # common code for all services
│   ├── events/                 # event type definitions (same for inproc and http)
│   │   ├── message_events.hpp      # MessageReceivedEvent
│   │   ├── response_events.hpp     # GenerateReplyResponse, GenerateEmbeddingResponse
│   │   ├── proactive_events.hpp    # ProactiveIntentEvent
│   │   ├── mood_events.hpp         # MoodChangedEvent
│   │   └── command_events.hpp      # SendMessageCommand
│   ├── config/                 # configuration, utilities
│   └── protocols/              # interfaces (IChannel, IExternalService)
├── services/
│   ├── brain/                  # Brain Core
│   │   ├── CMakeLists.txt
│   │   └── src/
│   │       ├── main.cpp
│   │       ├── personality/
│   │       ├── memory/
│   │       ├── mood/
│   │       ├── proactive/
│   │       ├── semantic_router/
│   │       └── prompt_builder/
│   ├── telegram-channel/       # Telegram Channel
│   │   ├── CMakeLists.txt
│   │   └── src/
│   │       ├── main.cpp
│   │       ├── telegram/       # TDLib wrapper
│   │       ├── filters/        # message filters
│   │       └── presence/       # typing, delays
│   ├── discord-channel/        # Discord Channel (future)
│   ├── external-services/      # LLM + ComfyUI + TTS clients
│   │   ├── CMakeLists.txt
│   │   └── src/
│   │       ├── llm_client/
│   │       ├── comfy_client/
│   │       └── tts_client/
├── transport/                  # transport layer (changes at scaling)
│   ├── inproc/                 # InProcessBus — for MVP, one binary
│   └── http/                   # HTTPBus relay — for microservices
└── .gitignore
```

**Libraries (separate repos, CMake FetchContent):**
- `aw::tpl` — [github.com/ai-warevo/tpl](https://github.com/ai-warevo/tpl)
- `aw::tobus` — [github.com/ai-warevo/tobus](https://github.com/ai-warevo/tobus)

---

## 4. Tech Stack

| Component | Technology |
|---|---|
| Language | C++23 |
| Build | CMake ≥3.23, clang-18, libc++ |
| Telegram API | TDLib (userbot) |
| Async | C++23 coroutines (`aw::tpl`) |
| Event Bus | `aw::tobus` — `InProcessBus` (MVP) → `HTTPBus` (scaling) |
| LLM | Qwen3-VL-8B (llama.cpp, gguf), port 6969 |
| Photo Generation | ComfyUI, Flux 2 Klein, SDXL |
| Memory | SQLite by default, PostgreSQL possible |
| Vector Search | llama.cpp embeddings, cosine similarity |
| Containerization | Docker, docker-compose |
| Embeddings | llama.cpp `/api/embed` only (no Ollama) |

---

## 5. Current Status

### ✅ Infrastructure

| Component | Description |
|---|---|
| **LLM Server** | llama.cpp with Qwen3-VL-8B (CPU + GPU profiles), port 6969 |
| **ComfyUI Workflow** | All 3 phases of photo generation (portrait, dataset, utilities) |
| **Docker** | Service build and orchestration |

### 📖 Reference Code (OUTDATED)

| Path | Description |
|---|---|
| `reference/tdlib-stub/` | Extracted from official TDLib C++ example. Demonstrates auth flow (QR/phone/2FA), coroutine usage (`co_await send_query`), signal handling, session persistence. **Read for TDLib patterns — do NOT use as starting point.** See `reference/tdlib-stub/README.md`. |

### ❌ Not Implemented (Target Architecture)

| Module | Phase | Description |
|---|---|---|
| Event Bus | 1 | Typed pub/sub, thread-safe (`aw::tobus`), `InProcessBus` (MVP) |
| shared/events/ | 1 | Event type definitions: `MessageReceivedEvent`, `SendMessageCommand`, etc. |
| shared/protocols/ | 1 | Interfaces: `IChannel`, `IExternalService` |
| Telegram Channel | 2 | TDLib adapter, auth, event loop, dispatch via Bus |
| Message Filter | 2 | Own/foreign, fresh/old, chat type, content extraction |
| Presence Simulator | 3 | Reading delays, typing status, dynamic pauses |
| Message Buffer | 4 | Silence window 10s, message joining |
| Global Search | 5 | `searchMessages`, `searchChats`, `searchPublicChats` |
| Search In-Chat | 5 | `searchChatMessages`, `getMessage` |
| User Manager | 6 | `getUser`, `addContact`, `deleteContact`, `importContact` |
| Friend List | 6 | `getContacts`, `deleteContact` |
| Block List | 6 | `blockUser`, `unblockUser`, `getBlockedUsers` |
| Group Manager | 6 | `joinChat`, `leaveChat`, `createSupergroup`, `createChannel` |
| Channel Manager | 6 | `joinChat` (channel), `leaveChat`, `getChat` (public) |
| Media Handler | 6 | `getFile`, `uploadFile`, `getUserProfilePhotos` |
| Message Actions | 6 | `pinChatMessage`, `deleteMessages`, `editMessageText`, `forwardMessages` |
| LLM Client | 5 | HTTP to llama.cpp, generate + embed |
| Memory | 6 | Messages, facts, DB |
| Historical Ingestion | 7 | Telegram JSON export import, embeddings |
| Semantic Router | 8 | Cosine similarity, similar pair search |
| Prompt Builder | 9 | Dynamic context assembly |
| Proactive Engine | 10 | Initiative timers, schedule, triggers |
| ComfyUI Client | 11 | HTTP client for ComfyUI API |
| Web Scraper | 12 | RSS, news, public pages |
| Personality Engine | 13 | System prompt, digital twin, mood |
| TTS Client | 15 | Voice message synthesis |

---

## 6. MVP Roadmap

```
MVP 1 ──→ MVP 2 ──→ MVP 3 ──→ MVP 4 ──→ MVP 5 ──→ MVP 6
(Alpha)  (Beta)   (Alpha 2)  (Beta 2)   (RC)    (Release)
```

| MVP | Name | Goal |
|---|---|---|
| **1** | Alpha | Bot connected, behaves like a human (typing, delays, buffer), responds with stub |
| **2** | Beta | Bot responds via local LLM (Qwen3-VL-8B) |
| **3** | Alpha 2 | Bot remembers conversation history between sessions |
| **4** | Beta 2 | Bot searches the past, assembles personalized context |
| **5** | RC | Bot takes initiative, is emotional, has a personality |
| **6** | Release | Full-featured: photos, voice, web content, user management, moderation |

---

## 7. Data and Storage

| Path | Purpose |
|---|---|
| `data/tdlib_db/` | TDLib database (session, Telegram cache) |
| `data/user/` | User files (audio, media) |
| `data/models/` | GGUF models for llama.cpp |
| `db_data/` | Conversation history + embeddings (SQLite / PostgreSQL) |
| `ComfyUI-Shared/workflows/` | JSON workflows for photo generation |

---

## 8. Key Principles

1. **Event-driven:** all modules communicate via Event Bus. No direct calls between Channels and Brain.
2. **Clear boundaries:** each module is a self-contained responsibility. Interaction only through interfaces.
3. **Transport-agnostic:** `InProcessBus` (MVP) → `HTTPBus` (scaling). Same events, different transport. No domain code rewrite.
4. **External services are independent:** LLM, ComfyUI, TTS — separate processes, accessed via HTTP.
5. **Modules are replaceable:** Telegram → Discord without changing Brain.
6. **All embeddings via llama.cpp:** no Ollama.
7. **Trigger word:** `smlq_sfw`.

---

## 9. Important Details

- **Userbot, not API bot:** uses a regular Telegram account. Can send photos/voice like a real user. Telegram monitors spam — need to simulate human behavior. Requires QR / phone number / 2FA authorization.
- **Local LLM:** all text generation on own server, no external APIs.
- **Docker profiles:** LLM server runs on CPU or GPU, not simultaneously.

---

## 10. Open Questions

### Architecture

1. **HTTPBus relay deployment** — relay server runs as a separate container. Should it be part of `docker-compose.yml` or managed externally?
2. **When to scale?** — what triggers the split from one binary to multiple containers? (timeline, performance, team size?)

### Data

4. **Database choice** — SQLite (simple, single-file) vs PostgreSQL (multi-user, pgvector)? SQLite is fine for MVP, but pgvector may be needed for semantic search at scale.
5. **Vector index strategy** — llama.cpp embeddings are 4096-dim. SQLite vector module supports this, but Qdrant/pgvector may be faster. Decision needed at MVP 3-4.
6. **Embedding model** — same Qwen3-VL-8B for generation and embeddings, or a dedicated embedding model (smaller, faster)?

### Telegram

7. **Authorization method** — QR code (convenient for setup), phone SMS, or 2FA? Need to decide implementation path.
8. **Chat scope** — personal chats only, or also groups? Groups require @mention activation.
9. **Rate limiting** — Telegram userbot has anti-spam limits. What's the acceptable message rate? How to handle bursts?

### Brain

10. **Memory retention policy** — how long to keep conversation history? Auto-prune old messages? Sliding window vs TTL?
11. **Mood model granularity** — simple (happy/sad/neutral) vs detailed (Ekman emotions + energy + arousal)? Trade-off: complexity vs character richness.
12. **Proactive frequency** — how often should the bot initiate contact? Time-based (e.g. every 2-4 hours) or event-based (e.g. after seeing something interesting)?
13. **Digital twin data source** — where does the bot learn communication style from? Owner's past conversations? A provided text corpus?

### External Services

14. **TTS selection** — which TTS engine? (Coqui, Piper, XTTS, other?) Criteria: quality, speed, language support, self-hosted.
15. **LLM model lifecycle** — Qwen3-VL-8B is current model. How to handle model updates without downtime?

### Development

16. **CMake configuration style** — `add_subdirectory()` for local deps vs `FetchContent` for remote? Mixed approach for tpl/tobus?
17. **Testing strategy** — unit tests (Google Test?), integration tests, or both? Where do test files live relative to source?
18. **CI/CD** — GitHub Actions? What stages: build, test, lint, docker build?
