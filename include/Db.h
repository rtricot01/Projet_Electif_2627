#ifndef DB_H_INCLUDED
#define DB_H_INCLUDED

#include <string>
#include <string_view>
#include <utility>
#include <pqxx/pqxx>

namespace db {

std::string connectionStringFromEnv();

template <typename... Args>
pqxx::result exec(pqxx::work& tx, std::string_view sql, Args&&... args)
{
#if PQXX_VERSION_MAJOR > 7 || (PQXX_VERSION_MAJOR == 7 && PQXX_VERSION_MINOR >= 9)
    return tx.exec(sql, pqxx::params{std::forward<Args>(args)...});
#else
    return tx.exec_params(pqxx::zview{sql.data(), sql.size()}, std::forward<Args>(args)...);
#endif
}

}

#endif
