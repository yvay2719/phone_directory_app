#include "ContactDialog.h"
#include "Validator.h"

#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QMessageBox>
#include <QLabel>

ContactDialog::ContactDialog(
    const Contact *contact,
    QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(
        contact ? "Edit contact" : "Add contact");

    resize(550, 550);

    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout();

    m_firstName = new QLineEdit();
    m_lastName = new QLineEdit();
    m_middleName = new QLineEdit();
    m_address = new QLineEdit();
    m_birthDate = new QLineEdit();
    m_email = new QLineEdit();

    m_birthDate->setPlaceholderText("DD.MM.YYYY");

    form->addRow("First name *:", m_firstName);
    form->addRow("Last name *:", m_lastName);
    form->addRow("Middle name:", m_middleName);
    form->addRow("Address:", m_address);
    form->addRow("Birth date:", m_birthDate);
    form->addRow("Email *:", m_email);

    layout->addLayout(form);

    layout->addWidget(new QLabel("Phone numbers *:"));

    m_phoneTable = new QTableWidget();
    m_phoneTable->setSelectionBehavior(
        QAbstractItemView::SelectRows);

    m_phoneTable->setSelectionMode(
        QAbstractItemView::SingleSelection);

    m_phoneTable->setColumnCount(2);

    m_phoneTable->setHorizontalHeaderLabels({"Phone number",
                                             "Type"});

    m_phoneTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch);

    layout->addWidget(m_phoneTable);

    auto *phoneButtons = new QHBoxLayout();

    auto *addPhoneButton = new QPushButton("Add phone");
    auto *removePhoneButton = new QPushButton("Remove phone");

    phoneButtons->addWidget(addPhoneButton);
    phoneButtons->addWidget(removePhoneButton);
    phoneButtons->addStretch();

    layout->addLayout(phoneButtons);

    connect(
        addPhoneButton,
        &QPushButton::clicked,
        this,
        [this]()
        { addPhoneRow(); });

    connect(
        removePhoneButton,
        &QPushButton::clicked,
        this,
        [this]()
        { removePhoneRow(); });

    auto *dialogButtons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);

    layout->addWidget(dialogButtons);

    connect(
        dialogButtons,
        &QDialogButtonBox::accepted,
        this,
        &ContactDialog::accept);

    connect(
        dialogButtons,
        &QDialogButtonBox::rejected,
        this,
        &QDialog::reject);

    if (contact)
    {
        m_firstName->setText(
            QString::fromStdString(contact->getFirstName()));

        m_lastName->setText(
            QString::fromStdString(contact->getLastName()));

        m_middleName->setText(
            QString::fromStdString(contact->getMiddleName()));

        m_address->setText(
            QString::fromStdString(contact->getAddress()));

        m_birthDate->setText(
            QString::fromStdString(contact->getBirthDate()));

        m_email->setText(
            QString::fromStdString(contact->getEmail()));

        for (const auto &phone : contact->getPhoneNumbers())
        {
            addPhoneRow(
                QString::fromStdString(phone.getNumber()),
                phone.getType());
        }
    }
    else
    {
        addPhoneRow();
    }
}

void ContactDialog::addPhoneRow(
    const QString &number,
    PhoneNumber::Type type)
{
    int row = m_phoneTable->rowCount();

    m_phoneTable->insertRow(row);

    m_phoneTable->setItem(
        row,
        0,
        new QTableWidgetItem(number));

    auto *typeBox = new QComboBox();

    typeBox->addItems({"Work",
                       "Home",
                       "Service"});

    typeBox->setCurrentIndex(static_cast<int>(type));

    m_phoneTable->setCellWidget(row, 1, typeBox);
}

void ContactDialog::removePhoneRow()
{
    if (m_phoneTable->rowCount() <= 1)
    {
        QMessageBox::information(
            this,
            "Phone number required",
            "A contact must have at least one phone number.");

        return;
    }

    const int row = m_phoneTable->currentRow();

    if (row < 0)
    {
        QMessageBox::information(
            this,
            "Select phone",
            "Select a phone number to remove.");

        return;
    }

    m_phoneTable->removeRow(row);
}

std::string ContactDialog::firstName() const
{
    return m_firstName->text().toStdString();
}

std::string ContactDialog::lastName() const
{
    return m_lastName->text().toStdString();
}

std::string ContactDialog::middleName() const
{
    return m_middleName->text().toStdString();
}

std::string ContactDialog::address() const
{
    return m_address->text().toStdString();
}

std::string ContactDialog::birthDate() const
{
    return m_birthDate->text().toStdString();
}

std::string ContactDialog::email() const
{
    return m_email->text().toStdString();
}

std::vector<PhoneNumber> ContactDialog::phoneNumbers() const
{
    std::vector<PhoneNumber> phones;

    for (int row = 0; row < m_phoneTable->rowCount(); ++row)
    {
        auto *item = m_phoneTable->item(row, 0);

        auto *typeBox = qobject_cast<QComboBox *>(
            m_phoneTable->cellWidget(row, 1));

        if (!item || !typeBox)
            continue;

        phones.emplace_back(
            item->text().toStdString(),
            static_cast<PhoneNumber::Type>(
                typeBox->currentIndex()));
    }

    return phones;
}

void ContactDialog::accept()
{
    Contact contact(
        0,
        firstName(),
        lastName(),
        email(),
        phoneNumbers());

    contact.setMiddleName(middleName());
    contact.setAddress(address());
    contact.setBirthDate(birthDate());

    Validator::normalizeContact(contact);

    // Reusable error message
    auto showError = [this](
                         const QString &message,
                         QWidget *field)
    {
        QMessageBox::warning(
            this,
            "Invalid contact data",
            message);

        field->setFocus();
    };

    // Required names
    if (!Validator::isValidName(contact.getFirstName()))
    {
        showError(
            "Enter a valid first name.\n"
            "It must begin with a letter and may contain "
            "letters, digits, spaces and hyphens.",
            m_firstName);

        return;
    }

    if (!Validator::isValidName(contact.getLastName()))
    {
        showError(
            "Enter a valid last name.\n"
            "It must begin with a letter and may contain "
            "letters, digits, spaces and hyphens.",
            m_lastName);

        return;
    }

    // Optional middle name
    if (!contact.getMiddleName().empty() &&
        !Validator::isValidName(contact.getMiddleName()))
    {
        showError(
            "Enter a valid middle name or leave it empty.",
            m_middleName);

        return;
    }

    // Email
    if (!Validator::isValidEmail(contact.getEmail()))
    {
        showError(
            "Enter a valid email address.\n"
            "Example: adress@mail.ru",
            m_email);

        return;
    }

    // Optional birth date
    if (!contact.getBirthDate().empty() &&
        !Validator::isValidBirthDate(contact.getBirthDate()))
    {
        showError(
            "Enter a valid birth date in DD.MM.YYYY format.\n"
            "The date must be earlier than today.",
            m_birthDate);

        return;
    }

    // Phone numbers
    const auto &phones = contact.getPhoneNumbers();

    if (phones.empty())
    {
        showError(
            "At least one phone number is required.",
            m_phoneTable);

        return;
    }

    for (std::size_t i = 0; i < phones.size(); ++i)
    {
        if (!Validator::isValidPhone(phones[i].getNumber()))
        {
            showError(
                QString("Phone number #%1 is invalid.\n"
                        "Allowed formats:\n"
                        "+7XXXXXXXXXX\n"
                        "8XXXXXXXXXX\n"
                        "+7(XXX)XXXXXXX\n"
                        "8(XXX)XXXXXXX\n"
                        "+7(XXX)XXX-XX-XX\n"
                        "8(XXX)XXX-XX-XX")
                    .arg(i + 1),
                m_phoneTable);
            return;
        }
    }

    // Final validation
    if (!Validator::isValidContact(contact))
    {
        showError(
            "Please check the contact data.",
            m_phoneTable);

        return;
    }

    QDialog::accept();
}