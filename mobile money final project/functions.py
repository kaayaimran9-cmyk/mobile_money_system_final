"""SQLite-backed persistence with a dictionary-compatible interface for the app."""

import json
import sqlite3
from contextlib import contextmanager
from pathlib import Path


DATABASE_PATH = Path(__file__).resolve().with_name("mobile_money.db")

# Preserve the dictionary shapes consumed by gui.py and classes.py while storing
# each application's data in ordinary, typed SQL columns.
_TABLES = {
    "customer_data": ("customers", ("first_name", "last_name", "date_of_birth", "gender", "address"), ()),
    "account_data": ("accounts", ("contact", "customer", "pin", "account_balance"), ("account_balance",)),
    "deposit_data": ("deposits", ("contact", "deposit_amount", "time"), ("deposit_amount",)),
    "withdraw_data": ("withdrawals", ("contact", "withdraw_amount", "time"), ("withdraw_amount",)),
    "Money_transfer_data": ("money_transfers", ("send_amount", "receiver", "sender", "time"), ("send_amount",)),
    "transaction_data": ("merchant_payments", ("type", "contact", "merchant_code", "amount", "time"), ("amount",)),
    "merchant_data": ("merchants", ("name", "code", "contact", "balance"), ("balance",)),
    "payment_data": ("legacy_payments", ("name", "time"), ()),
}

_LEGACY_FILES = {
    "customer_data": "customer_data.json",
    "account_data": "account.json",
    "deposit_data": "deposit.json",
    "withdraw_data": "withdraw.json",
    "Money_transfer_data": "money_transfer.json",
    "transaction_data": "transaction.json",
    "merchant_data": "merchant.json",
    "payment_data": "payment.json",
}


def _connect():
    connection = sqlite3.connect(DATABASE_PATH, timeout=30)
    connection.row_factory = sqlite3.Row
    connection.execute("PRAGMA foreign_keys = ON")
    connection.execute("PRAGMA busy_timeout = 30000")
    return connection


@contextmanager
def _connection():
    connection = _connect()
    try:
        yield connection
        connection.commit()
    except Exception:
        connection.rollback()
        raise
    finally:
        connection.close()


def _create_schema(connection):
    for _name, (table, fields, _numeric_fields) in _TABLES.items():
        columns = ["record_key TEXT PRIMARY KEY"]
        for field in fields:
            sql_type = "TEXT"
            columns.append(f'"{field}" {sql_type}')
        connection.execute(f'CREATE TABLE IF NOT EXISTS "{table}" ({", ".join(columns)})')


def _legacy_records(source_name):
    source = Path(__file__).resolve().with_name(source_name)
    if not source.exists():
        return {}
    try:
        with source.open("r", encoding="utf-8") as file:
            loaded = json.load(file)
        return loaded if isinstance(loaded, dict) else {}
    except (OSError, json.JSONDecodeError):
        return {}


def _insert_records(connection, table, fields, records):
    names = ("record_key", *fields)
    columns = ", ".join(f'"{name}"' for name in names)
    placeholders = ", ".join("?" for _ in names)
    rows = []
    for key, value in records.items():
        value = value if isinstance(value, dict) else {}
        rows.append((str(key), *(None if value.get(field) is None else str(value.get(field)) for field in fields)))
    connection.executemany(
        f'INSERT OR REPLACE INTO "{table}" ({columns}) VALUES ({placeholders})', rows
    )


def _initialize_database():
    with _connection() as connection:
        _create_schema(connection)
        # Import each existing JSON file once, only when its SQL table is empty.
        # Original JSON files are kept as untouched backups.
        for name, (table, fields, _numeric_fields) in _TABLES.items():
            row = connection.execute(f'SELECT COUNT(*) AS count FROM "{table}"').fetchone()
            if row["count"] == 0:
                legacy = _legacy_records(_LEGACY_FILES[name])
                if legacy:
                    _insert_records(connection, table, fields, legacy)


def _load_records(name):
    table, fields, numeric_fields = _TABLES[name]
    columns = ("record_key", *fields)
    selected_columns = ", ".join('"' + column + '"' for column in columns)
    with _connection() as connection:
        rows = connection.execute(
            f'SELECT {selected_columns} FROM "{table}" ORDER BY rowid'
        ).fetchall()
    result = {}
    for row in rows:
        record = {field: row[field] for field in fields}
        for field in numeric_fields:
            value = record[field]
            if value is not None:
                try:
                    record[field] = int(value)
                except (TypeError, ValueError):
                    pass
        result[row["record_key"]] = record
    return result


def _save_records(name, records):
    table, fields, _numeric_fields = _TABLES[name]
    with _connection() as connection:
        connection.execute(f'DELETE FROM "{table}"')
        _insert_records(connection, table, fields, records)


def load_customer_data():
    return _load_records("customer_data")


def load_account_data():
    return _load_records("account_data")


def load_transaction_data():
    return _load_records("transaction_data")


def load_money_transfer_data():
    return _load_records("Money_transfer_data")


def load_deposit_data():
    return _load_records("deposit_data")


def load_withdraw_data():
    return _load_records("withdraw_data")


def load_merchant_data():
    return _load_records("merchant_data")


def update_customer_data():
    _save_records("customer_data", customer_data)


def update_account_data():
    _save_records("account_data", account_data)


def update_transaction_data():
    _save_records("transaction_data", transaction_data)


def update_money_transfer_data():
    _save_records("Money_transfer_data", Money_transfer_data)


def update_deposit_data():
    _save_records("deposit_data", deposit_data)


def update_withdraw_data():
    _save_records("withdraw_data", withdraw_data)


def update_merchant_data():
    _save_records("merchant_data", merchant_data)


_initialize_database()

# Existing callers continue using these dictionaries and update functions.
merchant_data = load_merchant_data()
withdraw_data = load_withdraw_data()
deposit_data = load_deposit_data()
Money_transfer_data = load_money_transfer_data()
transaction_data = load_transaction_data()
account_data = load_account_data()
customer_data = load_customer_data()
payment_data = _load_records("payment_data")
