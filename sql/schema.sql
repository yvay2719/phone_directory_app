CREATE TABLE IF NOT EXISTS contacts (
    id INTEGER PRIMARY KEY,
    first_name TEXT NOT NULL,
    last_name TEXT NOT NULL,
    middle_name TEXT NOT NULL DEFAULT '',
    address TEXT NOT NULL DEFAULT '',
    birth_date TEXT NOT NULL DEFAULT '',
    email TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS phone_numbers (
    contact_id INTEGER NOT NULL
        REFERENCES contacts(id) ON DELETE CASCADE,

    position INTEGER NOT NULL,
    number TEXT NOT NULL,
    type INTEGER NOT NULL CHECK (type BETWEEN 0 AND 2),

    PRIMARY KEY (contact_id, position)
);