#include "models/AccountFactory.h"

#include "models/AdminAccount.h"
#include "models/BotAccount.h"
#include "models/FacultyAccount.h"
#include "models/SocietyAccount.h"
#include "models/StudentAccount.h"

#include <stdexcept>
#include <string>

Account* AccountFactory::create(std::uint8_t type_tag) {
    switch (static_cast<AccountType>(type_tag)) {
    case AccountType::Student: return new StudentAccount();
    case AccountType::Faculty: return new FacultyAccount();
    case AccountType::Society: return new SocietyAccount();
    case AccountType::Admin: return new AdminAccount();
    case AccountType::Bot: return new BotAccount();
    }
    throw std::runtime_error("Unknown account type tag " + std::to_string(type_tag));
}
