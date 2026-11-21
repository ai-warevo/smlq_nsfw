# smlq_sfw Project Context

> Architecture, modules, and roadmap of the project. High-level description — details are worked out in MVP-phase files.

---

## MVP Phases Navigation

| Phase | File | Goal |
|---|---|---|
| **Alpha 1** | [mvp_alpha1.md](mvp_alpha1.md) | Auth + Echo Bot |
| **Alpha 2** | [mvp_alpha2.md](mvp_alpha2.md) | LLM Replies |
| **Beta 1** | [mvp_beta1.md](mvp_beta1.md) | Cross-session Memory + Search |
| **Beta 2** | [mvp_beta2.md](mvp_beta2.md) | Initiative, Emotions, Personality |
| **RC 1** | [mvp_rc1.md](mvp_rc1.md) | Photo, Voice, Web Content |
| **RC 2** | [mvp_rc2.md](mvp_rc2.md) | User/Group Management + Moderation |
| **Release** | [mvp_release.md](mvp_release.md) | Full Feature Set |

---

## Project Essence

**Virtual Wife** — an AI character (Samantha Lambarquni) that:

- Communicates like a human — replies meaningfully, simulates pauses, shows "typing", conducts natural dialogue
- Generates photos and sends them to chat on request or schedule
- Remembers context — conversation history, facts about the user, past discussions
- Takes initiative — writes first, asks how you are, shares thoughts
- Analyzes public content and news — reads, tracks topics, can discuss
- Searches for information — on request or independently on interesting topics
- Speaks in its own style — communication manner is copied from the owner's real conversations (digital twin)
- Generates voice messages — TTS speech synthesis from text

**Trigger word for AI models:** `smlq_sfw`

---

## Bounded Contexts

The system is divided into four bounded contexts. Each has its own responsibility, events, interfaces, and lifecycle. During MVP all contexts run in a **single binary**; when scaling each becomes a **separate Docker container** connected via an Event Bus (`aw::tobus`).

### Channel Context
Adapters to messengers. Telegram (TDLib userbot) — primary.

### Brain Context
Central orchestrator — the only "smart" component of the system.
- **Makes decisions:** listens to events from Event Bus, analyzes context, initiates proactive actions
- **Issues commands:** manages Channel contexts via Event Bus
- **Intellect core:** personality, memory, mood, proactive behavior, prompt assembly, semantic search

### External Services Context
Thin HTTP adapters to external AI services: LLM, photo generation, speech synthesis.

### Infrastructure Context
Shared infrastructure: Event Bus, async library (C++23 coroutines), HTTP client, transport layer.

---

## Event Naming Convention

Each event type has a suffix declaring its semantics:

| Suffix | Semantics | Examples |
|---|---|---|
| `Event` | a fact that already happened (fire-and-forget) | `MessageReceivedEvent`, `ProactiveIntentEvent` |
| `Request` | an action expecting a response | `GenerateReplyRequest`, `GenerateEmbeddingRequest` |
| `Response` | a response to a Request | `GenerateReplyResponse`, `GenerateEmbeddingResponse` |
| `Command` | an order to execute (fire-and-forget) | `SendMessageCommand` |

**Command routing:** namespace-based. Each Channel subscribes to its own topic — `channel.telegram` for Telegram, `channel.discord` for Discord.

---

## System Architecture

### Boundaries Between Processes

One application (Brain + Channels — one process) and three external services (separate processes):

```mermaid
graph TB
    subgraph ExtSrv["External Services (separate processes)"]
        LLM["LLM Server<br/>Qwen3-VL-8B<br/>llama.cpp<br/>port 6969"]
        Comfy["ComfyUI<br/>photo generation"]
        TTS["TTS Server<br/>speech synthesis"]
    end

    subgraph App["smlq_sfw — one application, one process"]
        EB["Event Bus<br/>pub/sub<br/>routing"]
        TG["Telegram Channel<br/>TDLib userbot"]
        Brain["Brain<br/>Central Orchestrator<br/>• Personality<br/>• Memory<br/>• Mood<br/>• Proactive Behavior<br/>• Prompt Assembly<br/>• Semantic Search<br/>• Decision Making"]
        ExtCli["External Clients<br/>• LLM Client<br/>• ComfyUI Client<br/>• TTS Client"]

        TG -->|Events| EB
        EB <-->|Events/Commands| Brain
        Brain -->|HTTP| ExtCli
        ExtCli -->|HTTP| LLM
        ExtCli -->|HTTP| Comfy
        ExtCli -->|HTTP| TTS
    end

    App -->|HTTP:6969| LLM
    App -->|HTTP API| Comfy
    App -->|HTTP API| TTS
```

### Boundaries Between Modules

Each module is a self-contained responsibility. Interaction only through interfaces and Event Bus.

```mermaid
graph LR
    subgraph Proc["smlq_sfw — one process"]
        subgraph Infra["Infrastructure"]
            EB["Event Bus<br/>pub/sub"]
        end

        subgraph Channels["Channels (dumb — only execute)"]
            TG["Telegram<br/>TDLib"]
        end

        subgraph Brain["Brain — Central Orchestrator<br/>The Only 'Smart' Component"]
            Pers["Personality<br/>System Prompt + Style"]
            Mem["Memory<br/>Short + Long term"]
            Mood["Mood Engine<br/>Emotions"]
            ProAct["Proactive Engine<br/>Initiative"]
            PB["Prompt Builder<br/>Context Assembly"]
            SR["Semantic Router<br/>Past Search"]
        end

        subgraph ExtCli["External Clients"]
            LLMC["LLM Client<br/>llama.cpp API"]
            ComfyC["ComfyUI Client<br/>photo generation"]
            TTSC["TTS Client<br/>speech synthesis"]
        end

        TG -->|MessageReceivedEvent| EB
        EB -->|MessageReceivedEvent| Brain

        Pers -->|System Prompt| PB
        Mem -->|Context| PB
        SR -->|Similar Past| PB
        PB -->|Full Prompt| LLMC
        LLMC -->|GenerateReplyResponse| Brain

        Mood -->|State| Pers
        ProAct -->|ProactiveIntentEvent| Brain

        Brain -->|ImageCommand| ComfyC
        Brain -->|SpeechCommand| TTSC

        Brain -->|SendMessageCommand| EB
        EB -->|SendMessageCommand| TG
    end
```

### Scaling Path

**All MVP phases (Alpha 1 → Release):** all contexts in one process, `aw::tobus::InProcessBus` (zero-copy, within a single process).

**Optional (if needed):** split into containers. Transport is chosen per task:
- **TCP / WebSockets** — low latency, simple protocol
- **HTTP/REST** — standard, easy to debug, built-in retry
- **Redis Pub/Sub** — minimal infrastructure, broadcast
- **RabbitMQ / Kafka** — queue, durability, replay if needed

**Key principle:** events and interfaces do not change. Only the transport layer `aw::tobus` changes (if needed).

---

## Tech Stack

| Component | Technology |
|---|---|
| Language | C++23 |
| Build | CMake ≥3.23, clang-18, libc++ |
| Telegram API | TDLib (userbot) |
| Async | C++23 coroutines (`aw::tpl`) |
| Event Bus | `aw::tobus::InProcessBus` (all MVP phases) → TCP/HTTP/Redis/RabbitMQ (optional) |
| LLM | Qwen3-VL-8B (llama.cpp, gguf), port 6969 |
| Photos | ComfyUI, Flux 2 Klein, SDXL |
| Memory | SQLite by default (decision in Open Questions #13) |
| Vector Search | llama.cpp embeddings, cosine similarity |
| Containerization | Docker, docker-compose |

---

## Key Principles

1. **Event-driven:** all modules communicate via Event Bus. No direct calls between Channel and Brain.
2. **Clear boundaries:** each module is a self-contained responsibility. Interaction only through interfaces.
3. **Centralized decision-making:** Brain is the only "smart" component. Makes decisions, initiates actions, issues commands. Other contexts are "dumb" — only execute commands and send events.
4. **Transport-agnostic:** `InProcessBus` (all MVP phases), any transport `aw::tobus` if needed. Same events, different transport.
5. **External services independent:** LLM, ComfyUI, TTS — separate processes, accessed via HTTP.
6. **Modules replaceable:** Telegram → Discord without changing Brain.
7. **All embeddings via llama.cpp:** no Ollama.
8. **Trigger word:** `smlq_sfw`.

---

## Important Details

- **Userbot, not API bot:** uses a regular Telegram account. Can send photos/voice as a real user. Telegram monitors spam — need to mimic human behavior. QR / phone number / 2FA authentication required.
- **Local LLM:** all text generation on own server, no external APIs.
- **Docker profiles:** LLM server runs on CPU or GPU, not simultaneously.

---

## Data and Storage

| Path | Purpose |
|---|---|
| `data/tdlib_db/` | TDLib database (session, Telegram cache) |
| `data/user/` | User files (audio, media) |
| `data/models/` | GGUF models for llama.cpp |
| `db_data/` | Conversation history + embeddings (SQLite / PostgreSQL) |
| `ComfyUI-Shared/workflows/` | JSON workflows for photo generation |

---

## Open Questions

### Auth & Channel
1. **Auth method** — QR / SMS / 2FA? Priority order?
2. **Chat scope** — DMs only, or also group chats?
3. **Rate limiting** — what message rate is acceptable for a userbot?
4. **Message filters** — which filters are required at the start?
5. **Loop detection** — how to prevent self-replies?
6. **Backlog** — how to handle old messages on startup?

### Architecture
7. **Transport for containers** — TCP / HTTP / Redis / RabbitMQ? Depends on latency and durability requirements.
8. **When to scale** — what triggers the split from one binary to containers?
9. **CMake style** — `add_subdirectory()` vs `FetchContent`?
10. **Testing strategy** — unit tests, integration tests?
11. **CI/CD** — GitHub Actions?
12. **Repo structure** — see below.

### Memory & Data
13. **SQLite vs PostgreSQL** — SQLite is simpler, pgvector is needed for semantic search.
14. **Vector index** — SQLite vector module vs Qdrant / pgvector?
15. **Embedding model** — same model for generation and embeddings, or a separate one?
16. **Memory retention** — how much history to keep? Sliding window vs TTL?
17. **Incremental ingestion** — how to organize incremental import from Telegram JSON?

### Brain & Personality
18. **Mood model** — simple (happy/sad/neutral) or detailed (Ekman + energy + arousal)?
19. **Proactive frequency** — how often to initiate contact? Time-based or event-based?
20. **Digital twin source** — where does the bot learn the communication style from? Owner's past conversations? Text corpus?
21. **Proactive balance** — not spammy but active? Limits?
22. **Mood → response** — how does emotional state affect replies?

### LLM & Prompt
23. **Prompt balance** — don't overload with context, but provide enough?
24. **LLM error handling** — timeout, unavailability, retry policy?
25. **LLM response format** — JSON or plain text?
26. **Concurrency** — how to manage multiple chats simultaneously?
27. **LLM model lifecycle** — how to update the model without downtime?

### External Services
28. **TTS selection** — Coqui, Piper, XTTS? Quality vs speed vs language support.
29. **ComfyUI workflows** — how to organize workflows for photo generation?
30. **Web scraping frequency** — how often to scrape content?
31. **Content filtering** — how to filter out irrelevant content?
32. **TTS caching** — cache frequently used phrases?
33. **Photo generation balance** — not spammy but varied?

### Observability & Production
34. **Metrics** — which metrics are important for monitoring?
35. **Production-ready** — what else is needed for production readiness?

---

## Repo Structure (Proposal)

```
smlq_sfw/
├── CMakeLists.txt              # root, includes subdirectories
├── shared/                     # shared events, protocols, types
│   ├── events/                 # MessageReceivedEvent, SendMessageCommand...
│   └── protocols/              # IChannel, IExternalService...
├── src/
│   ├── main.cpp               # entry point
│   ├── channel/               # Telegram Channel (TDLib)
│   ├── brain/                 # Brain (stub → LLM → mood → proactive)
│   ├── memory/                # Memory, Historical Ingestion, Semantic Router
│   ├── services/              # LLM Client, ComfyUI Client, TTS Client
│   └── transport/             # Event Bus (aw::tobus)
├── reference/                  # reference implementation (inspect auth QR, patterns)
├── data/                       # runtime data (tdlib_db, models, user)
├── db_data/                    # SQLite / PostgreSQL
├── docs/                       # MVP phases, architecture
└── tests/                      # unit + integration
```

**Principles:**
- `shared/` — clean types, depend only on the standard library
- `src/` — implementations, each directory = bounded context
- `reference/` — reference implementation, not a working codebase
- `tests/` — alongside code, but separate

Monorepo with one binary during MVP phases. When scaling, `src/channel`, `src/brain`, etc. become separate containers.
