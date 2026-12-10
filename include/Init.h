#ifndef INIT_H_INCLUDED
#define INIT_H_INCLUDED

#include <string>

class Init
{
    private:
        std::string m_connection_string;
    public:
        explicit Init(const std::string& conn_str);
        void initTables();
        std::string getConnectionString() const;
};

#endif
