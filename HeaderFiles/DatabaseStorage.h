#pragma once

#include "IContactStorage.h"

#include <QString>
#include <vector>

class DatabaseStorage : public IContactStorage
{
public:
    explicit DatabaseStorage(
        const QString &databaseName,
        const QString &userName = QString(),
        const QString &hostName = QString());

    ~DatabaseStorage() override;

    DatabaseStorage(const DatabaseStorage &) = delete;
    DatabaseStorage &operator=(const DatabaseStorage &) = delete;

    void save(const std::vector<Contact> &contacts) override;
    std::vector<Contact> load() override;

private:
    QString m_connectionName;
};