#include "Validator.h"

#include <array>
#include <ctime>
#include <regex>
#include <string>

std::string Validator::trim(const std::string &value)
{
    const std::size_t start =
        value.find_first_not_of(" \t\n\r");

    if (start == std::string::npos)
    {
        return "";
    }

    const std::size_t end =
        value.find_last_not_of(" \t\n\r");

    return value.substr(start, end - start + 1);
}

bool Validator::isValidName(const std::string &name)
{
    const std::string cleanedName = trim(name);

    // Latin and Cyrillic letters, digits, spaces and hyphens.
    // The first character must be a letter.
    // The last character must be a letter or digit.
    static const std::regex pattern(
        R"((?:[A-Za-z]|\xD0[\x81\x90-\xBF]|\xD1[\x80-\x8F\x91])(?:(?:[A-Za-z0-9 -]|\xD0[\x81\x90-\xBF]|\xD1[\x80-\x8F\x91])*(?:[A-Za-z0-9]|\xD0[\x81\x90-\xBF]|\xD1[\x80-\x8F\x91]))?)");

    return std::regex_match(cleanedName, pattern);
}

bool Validator::isValidPhone(const std::string &phone)
{
    const std::string cleanedPhone = trim(phone);

    static const std::regex pattern(
        R"((\+7|8)([0-9]{10}|\([0-9]{3}\)([0-9]{7}|[0-9]{3}-[0-9]{2}-[0-9]{2})))");

    return std::regex_match(cleanedPhone, pattern);
}

bool Validator::isValidEmail(const std::string &email)
{
    const std::string cleanedEmail = trim(email);

    static const std::regex pattern(
        R"([A-Za-z0-9]+[ \t]*@[ \t]*[A-Za-z0-9]+(\.[A-Za-z0-9]+)+)");

    return std::regex_match(cleanedEmail, pattern);
}

bool Validator::isValidBirthDate(const std::string &birthDate)
{
    const std::string cleanedDate = trim(birthDate);

    static const std::regex pattern(
        R"([0-9]{2}\.[0-9]{2}\.[0-9]{4})");

    if (!std::regex_match(cleanedDate, pattern))
    {
        return false;
    }

    const int day = std::stoi(cleanedDate.substr(0, 2));
    const int month = std::stoi(cleanedDate.substr(3, 2));
    const int year = std::stoi(cleanedDate.substr(6, 4));

    if (year < 1 ||
        month < 1 || month > 12 ||
        day < 1 || day > 31)
    {
        return false;
    }

    const bool isLeapYear =
        (year % 4 == 0 && year % 100 != 0) ||
        (year % 400 == 0);

    const std::array<int, 12> daysInMonth = {
        31,
        isLeapYear ? 29 : 28,
        31, 30, 31, 30,
        31, 31, 30, 31,
        30, 31};

    if (day > daysInMonth[month - 1])
    {
        return false;
    }

    const std::time_t now = std::time(nullptr);
    const std::tm *today = std::localtime(&now);

    if (today == nullptr)
    {
        return false;
    }

    const int currentYear = today->tm_year + 1900;
    const int currentMonth = today->tm_mon + 1;
    const int currentDay = today->tm_mday;

    if (year > currentYear)
    {
        return false;
    }

    if (year == currentYear && month > currentMonth)
    {
        return false;
    }

    if (year == currentYear &&
        month == currentMonth &&
        day >= currentDay)
    {
        return false;
    }

    return true;
}

bool Validator::isValidContact(const Contact &contact)
{
    // Required fields
    if (!isValidName(contact.getFirstName()) ||
        !isValidName(contact.getLastName()) ||
        !isValidEmail(contact.getEmail()))
    {
        return false;
    }

    // Optional fields
    if (!trim(contact.getMiddleName()).empty() &&
        !isValidName(contact.getMiddleName()))
    {
        return false;
    }

    if (!trim(contact.getBirthDate()).empty() &&
        !isValidBirthDate(contact.getBirthDate()))
    {
        return false;
    }

    // At least one phone number is required
    const auto &phones = contact.getPhoneNumbers();

    if (phones.empty())
    {
        return false;
    }

    for (const auto &phone : phones)
    {
        if (!isValidPhone(phone.getNumber()))
        {
            return false;
        }

        // Check the phone type
        switch (phone.getType())
        {
        case PhoneNumber::Type::Work:
        case PhoneNumber::Type::Home:
        case PhoneNumber::Type::Service:
            break;

        default:
            return false;
        }
    }

    return true;
}

void Validator::normalizeContact(Contact &contact)
{
    contact.setFirstName(trim(contact.getFirstName()));
    contact.setLastName(trim(contact.getLastName()));
    contact.setMiddleName(trim(contact.getMiddleName()));
    contact.setAddress(trim(contact.getAddress()));
    contact.setBirthDate(trim(contact.getBirthDate()));

    // Normalize email
    std::string email = trim(contact.getEmail());

    const std::size_t atPos = email.find('@');

    if (atPos != std::string::npos)
    {
        const std::string username =
            trim(email.substr(0, atPos));

        const std::string domain =
            trim(email.substr(atPos + 1));

        email = username + "@" + domain;
    }

    contact.setEmail(email);

    // Normalize phone numbers
    const std::size_t phoneCount =
        contact.getPhoneNumbers().size();

    for (std::size_t i = 0; i < phoneCount; ++i)
    {
        PhoneNumber phone = contact.getPhoneNumbers()[i];

        phone.setNumber(trim(phone.getNumber()));

        contact.editPhoneNumber(i, phone);
    }
}