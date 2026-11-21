# MVP RC 2 — User Management + Moderation

## Goal

The bot can manage contacts, groups, channels, and moderate content. Expansion of Telegram userbot capabilities.

## Scope

- Contact management (add, remove, block)
- Group and channel management (join, leave, create)
- Message moderation (pin, delete, edit, mute)
- Media operations (upload, download)
- Bot profile (username, bio, photo)

## Modules

### User Manager
- Getting user information (`getUser`, `getChat`)
- Adding a contact (`addContact`, `importContact`)
- Deleting a contact (`deleteContact`)
- Blocking / unblocking (`blockUser`, `unblockUser`)
- Contact and blocked lists (`getContacts`, `getBlockedUsers`)

### Group / Channel Manager
- Joining / leaving groups (`joinChat`, `leaveChat`)
- Subscribing / unsubscribing from channels (`joinChat`, `leaveChat` for channel type)
- Creating groups and channels (`createSupergroup`, `createChannel`)
- Getting group members (`getChatMembers`)
- Reading public channels (`getChat` + `searchChatMessages`)

### Message Actions
- Pinning a message (`pinChatMessage`)
- Deleting messages (`deleteMessages`)
- Editing own message (`editMessageText`)
- Replying to a message (`sendMessage` with `reply_to_message_id`)
- Forwarding messages (`forwardMessages`)

### Media Handler
- Uploading files (`uploadFile`)
- Downloading files (`getFile`)
- Getting profile photos (`getUserProfilePhotos`)
- Profile settings (username, bio, photo)

## Questions for AI

- Which Telegram userbot operations are needed at the start?
- How to organize access to management (commands, API)?
- How to handle rate limiting from Telegram?
- How to securely store session data?
- Which operations require user confirmation?

## Success Criteria

- [ ] Bot can add/remove contacts
- [ ] Bot can block/unblock users
- [ ] Bot can join/leave groups and channels
- [ ] Bot can pin/delete/edit messages
- [ ] Bot can upload/download files
- [ ] Bot handles rate limiting correctly
- [ ] All operations run stably
