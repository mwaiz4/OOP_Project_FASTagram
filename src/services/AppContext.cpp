#include "services/AppContext.h"

#include "core/Session.h"
#include "services/UserManager.h"

Account* AppContext::me() const { return users.find(session.current_id()); }
int AppContext::my_id() const { return session.current_id(); }
