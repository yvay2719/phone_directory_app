#include "MainWindow.h"

#include <QWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QHeaderView>
#include <QAbstractItemView>
#include <QStringList>
#include <QStatusBar>

#include "ContactDialog.h"
#include <QMessageBox>
#include <exception>

MainWindow::MainWindow(PhoneBook &phoneBook, QWidget *parent)
    : QMainWindow(parent),
      m_phoneBook(phoneBook)
{
    setWindowTitle("Phone Directory");
    resize(1100, 650);

    auto *centralWidget = new QWidget(this);
    auto *mainLayout = new QVBoxLayout(centralWidget);

    // Search

    auto *searchLayout = new QHBoxLayout();

    auto *searchLabel = new QLabel("Search:");

    m_searchEdit = new QLineEdit();
    m_searchEdit->setPlaceholderText(
        "Search by name, address, email or phone...");

    searchLayout->addWidget(searchLabel);
    searchLayout->addWidget(m_searchEdit);

    mainLayout->addLayout(searchLayout);

    // Contact actions

    auto *actionLayout = new QHBoxLayout();

    auto *addButton = new QPushButton("Add contact");
    auto *editButton = new QPushButton("Edit contact");
    auto *removeButton = new QPushButton("Delete contact");

    actionLayout->addWidget(addButton);
    actionLayout->addWidget(editButton);
    actionLayout->addWidget(removeButton);
    actionLayout->addStretch();

    mainLayout->addLayout(actionLayout);

    connect(
        addButton,
        &QPushButton::clicked,
        this,
        [this]()
        {
            addContact();
        });

    connect(
        editButton,
        &QPushButton::clicked,
        this,
        [this]()
        {
            editContact();
        });

    connect(
        removeButton,
        &QPushButton::clicked,
        this,
        [this]()
        {
            removeContact();
        });
    // Sorting

    auto *sortLayout = new QHBoxLayout();

    m_sortField = new QComboBox();

    m_sortField->addItems({"ID",
                           "First name",
                           "Last name",
                           "Middle name",
                           "Address",
                           "Birth date",
                           "Email",
                           "Phone number"});

    m_sortDirection = new QComboBox();

    m_sortDirection->addItems({"Ascending",
                               "Descending"});

    auto *sortButton = new QPushButton("Sort");

    sortLayout->addWidget(new QLabel("Sort by:"));
    sortLayout->addWidget(m_sortField);
    sortLayout->addWidget(m_sortDirection);
    sortLayout->addWidget(sortButton);
    sortLayout->addStretch();

    mainLayout->addLayout(sortLayout);

    // Contacts table

    m_table = new QTableWidget();

    m_table->setColumnCount(8);

    m_table->setHorizontalHeaderLabels({"ID",
                                        "First name",
                                        "Last name",
                                        "Middle name",
                                        "Address",
                                        "Birth date",
                                        "Email",
                                        "Phone numbers"});

    m_table->setEditTriggers(
        QAbstractItemView::NoEditTriggers);

    m_table->setSelectionBehavior(
        QAbstractItemView::SelectRows);

    m_table->setSelectionMode(
        QAbstractItemView::SingleSelection);

    m_table->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Interactive);

    m_table->horizontalHeader()->setStretchLastSection(true);

    m_table->setAlternatingRowColors(true);

    mainLayout->addWidget(m_table);

    setCentralWidget(centralWidget);

    statusBar()->showMessage("Phone directory is ready");

    // Signals and slots

    connect(
        m_searchEdit,
        &QLineEdit::textChanged,
        this,
        [this]()
        {
            refreshContacts();
        });

    connect(
        sortButton,
        &QPushButton::clicked,
        this,
        [this]()
        {
            sortContacts();
        });

    refreshContacts();
}

void MainWindow::refreshContacts()
{
    const int selectedId = selectedContactId();

    const std::string query =
        m_searchEdit->text().toStdString();

    const auto contacts =
        m_phoneBook.searchContacts(query);

    m_table->setRowCount(0);
    m_table->setRowCount(static_cast<int>(contacts.size()));

    for (int row = 0; row < static_cast<int>(contacts.size()); ++row)
    {
        const Contact &contact = contacts[row];

        QStringList phoneNumbers;

        for (const auto &phone : contact.getPhoneNumbers())
        {
            QString type;

            switch (phone.getType())
            {
            case PhoneNumber::Type::Work:
                type = "Work";
                break;

            case PhoneNumber::Type::Home:
                type = "Home";
                break;

            case PhoneNumber::Type::Service:
                type = "Service";
                break;
            }

            phoneNumbers << (QString::fromStdString(phone.getNumber()) +
                             " (" + type + ")");
        }

        const QStringList values = {
            QString::number(contact.getId()),
            QString::fromStdString(contact.getFirstName()),
            QString::fromStdString(contact.getLastName()),
            QString::fromStdString(contact.getMiddleName()),
            QString::fromStdString(contact.getAddress()),
            QString::fromStdString(contact.getBirthDate()),
            QString::fromStdString(contact.getEmail()),
            phoneNumbers.join(", ")};

        for (int column = 0; column < values.size(); ++column)
        {
            m_table->setItem(
                row,
                column,
                new QTableWidgetItem(values[column]));
        }
    }

    if (selectedId > 0)
    {
        for (int row = 0; row < m_table->rowCount(); ++row)
        {
            const auto *item = m_table->item(row, 0);

            if (item && item->text().toInt() == selectedId)
            {
                m_table->selectRow(row);
                break;
            }
        }
    }

    statusBar()->showMessage(
        QString("Contacts displayed: %1").arg(contacts.size()));
}

void MainWindow::sortContacts()
{
    auto field = static_cast<PhoneBook::SortField>(
        m_sortField->currentIndex());

    bool ascending =
        m_sortDirection->currentIndex() == 0;

    m_phoneBook.sortContacts(field, ascending);

    refreshContacts();
}

int MainWindow::selectedContactId() const
{
    int row = m_table->currentRow();

    if (row < 0)
        return -1;

    auto *item = m_table->item(row, 0);

    if (!item)
        return -1;

    bool ok = false;
    const int id = item->text().toInt(&ok);
    return ok && id > 0 ? id : -1;
}

void MainWindow::addContact()
{
    ContactDialog dialog(nullptr, this);

    if (dialog.exec() != QDialog::Accepted)
        return;

    try
    {
        bool added = m_phoneBook.addContact(
            dialog.firstName(),
            dialog.lastName(),
            dialog.email(),
            dialog.phoneNumbers(),
            dialog.middleName(),
            dialog.address(),
            dialog.birthDate());

        if (!added)
        {
            QMessageBox::warning(
                this,
                "Invalid data",
                "Contact could not be added.");

            return;
        }

        refreshContacts();
    }
    catch (const std::exception &e)
    {
        QMessageBox::critical(
            this,
            "Storage error",
            e.what());
    }
}

void MainWindow::editContact()
{
    int id = selectedContactId();

    if (id < 0)
    {
        QMessageBox::information(
            this,
            "Select contact",
            "Please select a contact first.");

        return;
    }

    for (const auto &contact : m_phoneBook.getContacts())
    {
        if (contact.getId() != id)
            continue;

        ContactDialog dialog(&contact, this);

        if (dialog.exec() != QDialog::Accepted)
            return;

        try
        {
            bool updated = m_phoneBook.editContact(
                id,
                dialog.firstName(),
                dialog.lastName(),
                dialog.email(),
                dialog.phoneNumbers(),
                dialog.middleName(),
                dialog.address(),
                dialog.birthDate());

            if (!updated)
            {
                QMessageBox::warning(
                    this,
                    "Invalid data",
                    "Contact could not be updated.");

                return;
            }

            refreshContacts();
        }
        catch (const std::exception &e)
        {
            QMessageBox::critical(
                this,
                "Storage error",
                e.what());
        }

        return;
    }

    QMessageBox::warning(
        this,
        "Contact not found",
        "The selected contact no longer exists.");

    refreshContacts();
}

void MainWindow::removeContact()
{
    int id = selectedContactId();

    if (id < 0)
    {
        QMessageBox::information(
            this,
            "Select contact",
            "Please select a contact first.");

        return;
    }

    auto answer = QMessageBox::question(
        this,
        "Delete contact",
        "Are you sure you want to delete this contact?",
        QMessageBox::Yes | QMessageBox::No);

    if (answer != QMessageBox::Yes)
        return;

    try
    {
        if (!m_phoneBook.removeContact(id))
        {
            QMessageBox::warning(
                this,
                "Contact not found",
                "The contact was not found.");
        }

        refreshContacts();
    }
    catch (const std::exception &e)
    {
        QMessageBox::critical(
            this,
            "Storage error",
            e.what());
    }
}