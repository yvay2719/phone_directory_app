#include "PhoneBook.h"
#include "FileStorage.h"
#include "DatabaseStorage.h"
#include "MainWindow.h"

#include <QApplication>
#include <QString>
#include <QMessageBox>

#include <memory>
#include <string>
#include <exception>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    try
    {
        std::unique_ptr<IContactStorage> storage;

        if (argc == 1)
        {
            storage = std::make_unique<FileStorage>(
                "contacts.txt");
        }
        else if (argc == 2 &&
                 std::string(argv[1]) == "--db")
        {
            storage = std::make_unique<DatabaseStorage>(
                "phone_directory",
                QString::fromLocal8Bit(qgetenv("USER")));
        }
        else
        {
            QMessageBox::warning(
                nullptr,
                "Invalid arguments",
                "Usage: phonebook_gui [--db]");

            return 1;
        }

        PhoneBook phoneBook(std::move(storage));

        MainWindow window(phoneBook);
        window.show();

        return app.exec();
    }
    catch (const std::exception &e)
    {
        QMessageBox::critical(
            nullptr,
            "Application error",
            e.what());

        return 1;
    }
}