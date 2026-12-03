#pragma once

#include "core/Session.h"
#include "services/UserManager.h"

class Account;
class BadgeCatalog;
class ChatManager;
class EventBus;
class FileManager;
class GroupManager;
class ImageStore;
class NetworkLink;
class NotificationManager;
class PostManager;
class ReportQueue;
class SearchEngine;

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
    ReportQueue& reports;
    NetworkLink& network;

    Account* me() const { return users.find(session.current_id()); }  // the signed-in account, or nullptr
    int my_id() const { return session.current_id(); }
};
