#pragma once

class Account;
class BadgeCatalog;
class ChatManager;
class EventBus;
class FileManager;
class GroupManager;
class ImageStore;
class NotificationManager;
class PostManager;
class SearchEngine;
class Session;
class UserManager;

// The services every screen needs, handed out as one bundle of references.
// Application owns all of these objects; AppContext owns none of them.
struct AppContext {
    Session& session;
    EventBus& events;
    FileManager& files;
    ImageStore& images;
    UserManager& users;
    PostManager& posts;
    ChatManager& chats;
    NotificationManager& notifications;
    SearchEngine& search;
    GroupManager& groups;
    BadgeCatalog& badges;

    Account* me() const;  // the signed-in account, or nullptr
    int my_id() const;
};
