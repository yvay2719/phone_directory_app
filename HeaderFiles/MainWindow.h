#pragma once

#include "PhoneBook.h"

#include <QMainWindow>

class QTableWidget;
class QLineEdit;
class QComboBox;

class MainWindow : public QMainWindow
{
public:
    explicit MainWindow(PhoneBook &phoneBook, QWidget *parent = nullptr);

private:
    PhoneBook &m_phoneBook;

    QTableWidget *m_table;
    QLineEdit *m_searchEdit;
    QComboBox *m_sortField;
    QComboBox *m_sortDirection;

    void refreshContacts();
    void sortContacts();

    void addContact();
    void editContact();
    void removeContact();

    int selectedContactId() const;
};