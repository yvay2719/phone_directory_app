#pragma once

#include "Contact.h"

#include <QDialog>
#include <QLineEdit>
#include <QTableWidget>

#include <string>
#include <vector>

class ContactDialog : public QDialog
{
public:
    explicit ContactDialog(
        const Contact *contact = nullptr,
        QWidget *parent = nullptr);

    std::string firstName() const;
    std::string lastName() const;
    std::string middleName() const;
    std::string address() const;
    std::string birthDate() const;
    std::string email() const;

    std::vector<PhoneNumber> phoneNumbers() const;

    void accept() override;

private:
    QLineEdit *m_firstName;
    QLineEdit *m_lastName;
    QLineEdit *m_middleName;
    QLineEdit *m_address;
    QLineEdit *m_birthDate;
    QLineEdit *m_email;

    QTableWidget *m_phoneTable;

    void addPhoneRow(
        const QString &number = QString(),
        PhoneNumber::Type type = PhoneNumber::Type::Home);

    void removePhoneRow();
};