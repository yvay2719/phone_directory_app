#include "DatabaseStorage.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QUuid>
#include <QVariant>

#include <stdexcept>
#include <unordered_map>
#include <utility>

// Connection to PostgreSQL

DatabaseStorage::DatabaseStorage(
    const QString &databaseName,
    const QString &userName,
    const QString &hostName)
{
    m_connectionName = "phonebook_" +
                       QUuid::createUuid().toString(QUuid::WithoutBraces);

    QSqlDatabase database =
        QSqlDatabase::addDatabase("QPSQL", m_connectionName);

    database.setDatabaseName(databaseName);

    if (!userName.isEmpty())
        database.setUserName(userName);

    if (!hostName.isEmpty())
        database.setHostName(hostName);

    if (!database.open())
    {
        const std::string error =
            database.lastError().text().toStdString();

        database = QSqlDatabase();
        QSqlDatabase::removeDatabase(m_connectionName);

        throw std::runtime_error(
            "Cannot connect to PostgreSQL: " + error);
    }
}

// Close connection

DatabaseStorage::~DatabaseStorage()
{
    {
        QSqlDatabase database =
            QSqlDatabase::database(m_connectionName, false);

        if (database.isValid())
            database.close();
    }

    QSqlDatabase::removeDatabase(m_connectionName);
}

// Save contacts

void DatabaseStorage::save(const std::vector<Contact> &contacts)
{
    QSqlDatabase database = QSqlDatabase::database(m_connectionName);

    if (!database.isOpen())
    {
        throw std::runtime_error(
            "PostgreSQL connection is not open");
    }

    if (!database.transaction())
    {
        throw std::runtime_error(
            "Cannot start transaction: " +
            database.lastError().text().toStdString());
    }

    try
    {
        QSqlQuery query(database);

        // Replace stored contacts
        // Phone numbers are removed by ON DELETE CASCADE

        if (!query.exec("DELETE FROM contacts"))
        {
            throw std::runtime_error(
                query.lastError().text().toStdString());
        }

        QSqlQuery contactQuery(database);

        if (!contactQuery.prepare(
                "INSERT INTO contacts "
                "(id, first_name, last_name, middle_name, "
                "address, birth_date, email) "
                "VALUES (?, ?, ?, ?, ?, ?, ?)"))
        {
            throw std::runtime_error(
                contactQuery.lastError().text().toStdString());
        }

        QSqlQuery phoneQuery(database);

        if (!phoneQuery.prepare(
                "INSERT INTO phone_numbers "
                "(contact_id, position, number, type) "
                "VALUES (?, ?, ?, ?)"))
        {
            throw std::runtime_error(
                phoneQuery.lastError().text().toStdString());
        }

        for (const auto &contact : contacts)
        {
            contactQuery.bindValue(0, contact.getId());
            contactQuery.bindValue(
                1, QString::fromStdString(contact.getFirstName()));
            contactQuery.bindValue(
                2, QString::fromStdString(contact.getLastName()));
            contactQuery.bindValue(
                3, QString::fromStdString(contact.getMiddleName()));
            contactQuery.bindValue(
                4, QString::fromStdString(contact.getAddress()));
            contactQuery.bindValue(
                5, QString::fromStdString(contact.getBirthDate()));
            contactQuery.bindValue(
                6, QString::fromStdString(contact.getEmail()));

            if (!contactQuery.exec())
            {
                throw std::runtime_error(
                    contactQuery.lastError().text().toStdString());
            }

            const auto &phones = contact.getPhoneNumbers();

            for (std::size_t i = 0; i < phones.size(); ++i)
            {
                phoneQuery.bindValue(0, contact.getId());
                phoneQuery.bindValue(1, static_cast<int>(i));
                phoneQuery.bindValue(
                    2, QString::fromStdString(phones[i].getNumber()));
                phoneQuery.bindValue(
                    3, static_cast<int>(phones[i].getType()));

                if (!phoneQuery.exec())
                {
                    throw std::runtime_error(
                        phoneQuery.lastError().text().toStdString());
                }
            }
        }

        if (!database.commit())
        {
            throw std::runtime_error(
                database.lastError().text().toStdString());
        }
    }
    catch (...)
    {
        database.rollback();
        throw;
    }
}

std::vector<Contact> DatabaseStorage::load()
{
    QSqlDatabase database =
        QSqlDatabase::database(m_connectionName);

    if (!database.isOpen())
    {
        throw std::runtime_error(
            "PostgreSQL connection is not open");
    }

    std::vector<Contact> contacts;
    std::unordered_map<int, std::size_t> contactIndexes;

    // Load contacts
    QSqlQuery contactQuery(database);

    if (!contactQuery.exec(
            "SELECT id, first_name, last_name, middle_name, "
            "address, birth_date, email "
            "FROM contacts ORDER BY id"))
    {
        throw std::runtime_error(
            contactQuery.lastError().text().toStdString());
    }

    while (contactQuery.next())
    {
        const int id = contactQuery.value(0).toInt();

        Contact contact(
            id,
            contactQuery.value(1).toString().toStdString(),
            contactQuery.value(2).toString().toStdString(),
            contactQuery.value(6).toString().toStdString(),
            {});

        contact.setMiddleName(
            contactQuery.value(3).toString().toStdString());

        contact.setAddress(
            contactQuery.value(4).toString().toStdString());

        contact.setBirthDate(
            contactQuery.value(5).toString().toStdString());

        contactIndexes[id] = contacts.size();

        contacts.push_back(std::move(contact));
    }

    // Load phone numbers
    QSqlQuery phoneQuery(database);

    if (!phoneQuery.exec(
            "SELECT contact_id, number, type "
            "FROM phone_numbers "
            "ORDER BY contact_id, position"))
    {
        throw std::runtime_error(
            phoneQuery.lastError().text().toStdString());
    }

    while (phoneQuery.next())
    {
        const int contactId = phoneQuery.value(0).toInt();

        const auto it = contactIndexes.find(contactId);

        if (it == contactIndexes.end())
        {
            throw std::runtime_error(
                "Phone number references unknown contact");
        }

        const std::string number =
            phoneQuery.value(1).toString().toStdString();

        const int type = phoneQuery.value(2).toInt();

        if (type < 0 || type > 2)
        {
            throw std::runtime_error(
                "Invalid phone type in database");
        }

        PhoneNumber phone(
            number,
            static_cast<PhoneNumber::Type>(type));

        contacts[it->second].addPhoneNumber(phone);
    }

    return contacts;
}