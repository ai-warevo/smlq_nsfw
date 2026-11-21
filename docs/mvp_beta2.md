# MVP Beta 2 — Initiative, Emotions, Personality

## Goal

The bot takes initiative — writes first, asks how you are, shares thoughts. Has an emotional state and speaks in its own style (digital twin).

## Scope

- Emotional state (mood, emotions)
- Proactive behavior (initiative, triggers, schedule)
- Personality and communication style (digital twin)
- Enhanced prompt with emotional context

## Modules

### Mood Engine
- Emotional state: mood, emotions, energy level
- Update based on conversation context
- Mood affects reply style
- Simple model (happy/sad/neutral) or detailed (Ekman + energy + arousal)?

### Proactive Engine
- Timers and schedule — when to write first
- Triggers — events that initiate proactive messages
- Content for proactive messages (what to write?)
- Avoiding spam — limit on proactive messages

### Personality Engine
- System prompt for the character
- Communication style — copied from owner's real conversations (digital twin)
- Tone, vocabulary, manner of expression
- Style adaptation to context

### Prompt Builder
- Collecting the full prompt: context + history + emotions + personality
- Emotional context — current mood affects tone
- Personality context — communication style from digital twin

### Brain
- Subscribe to `ProactiveIntentEvent`
- Decision: write first or wait?
- Collect proactive prompt
- Generate proactive messages

## Questions for AI

- Which emotion model to use? Simple vs detailed — trade-off?
- How often should the bot initiate contact? Time-based or event-based?
- Where to get data for digital twin? Owner's past conversations? Text corpus?
- How to balance initiative — not spammy but active?
- How does emotional state affect replies?

## Success Criteria

- [ ] Bot writes first on schedule or trigger
- [ ] Bot shows emotions in replies
- [ ] Bot speaks in its own style (digital twin)
- [ ] Emotional state updates in real time
- [ ] Proactive messages do not turn into spam
- [ ] Bot asks questions, shows interest
