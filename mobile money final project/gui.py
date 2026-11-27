"""Flask interface for the existing mobile money classes and JSON files ."""

from flask import Flask, flash, redirect, render_template, request, session, url_for

import functions as data
import classes
from classes import Account, Customer, Deposit, Merchant, Money_transfer, Payment, Withdraw


app = Flask(__name__)
app.secret_key = "mobile-money-local-session-key"


def account_for_contact(contact):
    return next((row for row in data.account_data.values()
                 if row.get("contact") == contact), None)


def login_required(view):
    def wrapped(*args, **kwargs):
        if account_for_contact(session.get("contact")) is None:
            flash("Please log in to continue.")
            return redirect(url_for("login"))
        return view(*args, **kwargs)
    wrapped.__name__ = view.__name__
    return wrapped


def next_key(records, prefix):
    return f"{prefix} {len(records) + 1:03} "


def form_int(name):
    try:
        return int(request.form.get(name, ""))
    except (TypeError, ValueError):
        return 0


@app.route("/")
@app.route("/Home.html")
def home():
    return render_template("Home.html")


@app.route("/Register_customer.html", methods=["GET", "POST"])
@app.route("/customer", methods=["GET", "POST"])
def register_customer():
    if request.method == "POST":
        fields = ("first_name", "last_name", "date_of_birth", "gender", "address")
        values = {key: request.form.get(key, "").strip() for key in fields}
        if not all(values.values()):
            flash("Please complete all customer fields.")
        else:
            Customer(**values)
            data.customer_data[next_key(data.customer_data, "Customer_")] = values
            data.update_customer_data()
            flash("Customer registered. Register an account to continue.")
            return redirect(url_for("register_customer"))
    return render_template("Register_customer.html", customers=data.customer_data.values())


@app.route("/Register_account.html", methods=["GET", "POST"])
@app.route("/account", methods=["GET", "POST"])
def register_account():
    if request.method == "POST":
        first_name = request.form.get("first_name", "").strip()
        last_name = request.form.get("last_name", "").strip()
        contact = request.form.get("contact", "").strip()
        pin = request.form.get("pin", "").strip()
        registered = any(c.get("first_name", "").casefold() == first_name.casefold()
                         and c.get("last_name", "").casefold() == last_name.casefold()
                         for c in data.customer_data.values())
        if not all((first_name, last_name, contact, pin)):
            flash("Please complete all account fields.")
        elif not registered:
            flash("Register as a customer first.")
        elif any(row.get("contact") == contact for row in data.account_data.values()):
            flash("That contact already has an account.")
        else:
            account = Account(first_name, last_name, contact, pin)
            account.set_balance()
            data.account_data[next_key(data.account_data, "Customer_")] = {
                "contact": contact,
                "customer": last_name,
                "pin": pin,
                "account_balance": 0,
            }
            data.update_account_data()
            flash("Account registered. Please log in.")
            return redirect(url_for("register_account"))
    return render_template("Register_account.html", accounts=data.account_data.values())


@app.route("/Login.html", methods=["GET", "POST"])
@app.route("/login", methods=["GET", "POST"])
def login():
    if request.method == "POST":
        contact = request.form.get("contact", "").strip()
        pin = request.form.get("pin", "").strip()
        account = account_for_contact(contact)
        if account and account.get("pin") == pin:
            session["contact"] = contact
            flash("Login successful.", "success")
            return redirect(url_for("dashboard"))
        flash("Contact or PIN is incorrect.")
    return render_template("Login.html", dashboard=False)


@app.route("/dashboard")
@login_required
def dashboard():
    account = account_for_contact(session["contact"])
    customer = next((row for row in data.customer_data.values()
                     if row.get("last_name") == account.get("customer")), None)
    return render_template("Login.html", dashboard=True, account=account, customer=customer)


@app.route("/logout")
def logout():
    session.pop("contact", None)
    flash("You have been logged out.", "success")
    return redirect(url_for("home"))


@app.route("/Deposit.html", methods=["GET", "POST"])
@app.route("/deposit", methods=["GET", "POST"])
@login_required
def deposit():
    if request.method == "POST":
        account = account_for_contact(session["contact"])
        amount = form_int("amount")
        if amount <= 0:
            flash("Enter an amount greater than zero.")
        else:
            transaction = Deposit(account["contact"], "deposit", amount, amount)
            transaction.get_balance()
            transaction.update_balance(amount)
            transaction_key = next_key(data.deposit_data, "Deposit_")
            data.deposit_data[transaction_key] = {
                "contact": account["contact"],
                "deposit_amount": amount,
                "time": str(classes.datetime.datetime.now()),
            }
            data.update_deposit_data()
            flash(transaction.set_transaction_id())
            return redirect(url_for("dashboard"))
    return render_template("Deposit.html")


@app.route("/withdraw.html", methods=["GET", "POST"])
@app.route("/withdraw", methods=["GET", "POST"])
@login_required
def withdraw():
    if request.method == "POST":
        account_data = account_for_contact(session["contact"])
        amount = form_int("amount")
        pin = request.form.get("pin", "")
        account = Account(account_data.get("customer", ""), "", account_data["contact"], account_data["pin"])
        account.set_balance()
        transaction = Withdraw(account_data["contact"], "withdraw", amount, amount, account)
        if pin != account_data.get("pin"):
            flash("PIN does not match.")
        elif amount <= 0:
            flash("Enter an amount greater than zero.")
        elif amount > account_data.get("account_balance", 0):
            flash("Insufficient balance.")
        else:
            status = transaction.set_transaction_id()
            transaction.update_balance(amount)
            data.withdraw_data[next_key(data.withdraw_data, "Withdraw_")] = {
                "contact": account_data["contact"],
                "withdraw_amount": amount,
                "time": str(classes.datetime.datetime.now()),
            }
            data.update_withdraw_data()
            flash(status)
            return redirect(url_for("dashboard"))
    return render_template("withdraw.html")


@app.route("/transfer_money.html", methods=["GET", "POST"])
@app.route("/transfer", methods=["GET", "POST"])
@login_required
def transfer():
    if request.method == "POST":
        sender = account_for_contact(session["contact"])
        receiver_contact = request.form.get("receiver_contact", "").strip()
        receiver = account_for_contact(receiver_contact)
        amount = form_int("amount")
        pin = request.form.get("pin", "")
        if pin != sender.get("pin"):
            flash("PIN does not match.")
        elif amount <= 0:
            flash("Enter an amount greater than zero.")
        elif receiver_contact == sender["contact"]:
            flash("You cannot send money to yourself.")
        elif receiver is None:
            flash("Recipient contact does not exist.")
        elif amount > sender.get("account_balance", 0):
            flash("Insufficient balance.")
        else:
            transaction = Money_transfer(sender["contact"], "send", amount, amount, receiver_contact, pin)
            transaction.get_balance()
            transaction.update_balance(amount)
            transaction.update_receiver_balance(amount)
            data.Money_transfer_data[next_key(data.Money_transfer_data, "Money_transfer_")] = {
                "send_amount": amount,
                "receiver": receiver_contact,
                "sender": sender["contact"],
                "time": str(classes.datetime.datetime.now()),
            }
            data.update_money_transfer_data()
            flash(transaction.set_transaction_id())
            return redirect(url_for("dashboard"))
    contacts = [row.get("contact") for row in data.account_data.values() if row.get("contact")]
    return render_template("transfer_money.html", contacts=contacts)


@app.route("/Merchant.html", methods=["GET", "POST"])
@app.route("/merchant", methods=["GET", "POST"])
@login_required
def merchant():
    if request.method == "POST":
        record = account_for_contact(session["contact"])
        code = request.form.get("merchant_code", "").strip()
        amount = form_int("amount")
        pin = request.form.get("pin", "")
        if pin != record.get("pin"):
            flash("PIN does not match.")
        elif not code or amount <= 0:
            flash("Enter a merchant code and an amount greater than zero.")
        elif amount > record.get("account_balance", 0):
            flash("Insufficient balance.")
        else:
            account = Account(record.get("customer", ""), "", record["contact"], record["pin"])
            account.set_balance()
            payment = Merchant(code, account)
            payment.update_acc_bal(amount, pin)
            data.transaction_data[f"Merchant_payment_{len(data.transaction_data) + 1:03}"] = {
                "type": "merchant",
                "contact": record["contact"],
                "merchant_code": code,
                "amount": amount,
                "time": str(classes.datetime.datetime.now()),
            }
            data.update_transaction_data()
            flash(f"Payment of UGX {amount} to merchant {code} successful.")
            return redirect(url_for("dashboard"))
    return render_template("Merchant.html")


@app.route("/Payment.html")
@app.route("/payments")
@login_required
def payments():
    contact = session["contact"]
    account = account_for_contact(contact)
    payment_account = Account(account.get("customer", ""), "", account["contact"], account.get("pin", ""))
    customer_row = next((row for row in data.customer_data.values()
                         if row.get("last_name") == account.get("customer")), {})
    customer = Customer(
        customer_row.get("first_name", ""), customer_row.get("last_name", ""),
        customer_row.get("date_of_birth", ""), customer_row.get("gender", ""),
        customer_row.get("address", ""),
    )
    records = []
    for kind in ("deposit", "withdraw", "send", "merchant"):
        payment = Payment(payment_account, kind, 0, customer)
        source = {
            "deposit": data.deposit_data,
            "withdraw": data.withdraw_data,
            "send": data.Money_transfer_data,
            "merchant": data.transaction_data,
        }[kind]
        for row in source.values():
            if kind == "deposit" and row.get("contact") == contact:
                records.append({"type": "Deposit", "amount": row.get("deposit_amount"), "details": "", "time": row.get("time")})
            elif kind == "withdraw" and row.get("contact") == contact:
                records.append({"type": "Withdrawal", "amount": row.get("withdraw_amount"), "details": "", "time": row.get("time")})
            elif kind == "send" and row.get("sender") == contact:
                records.append({"type": "Transfer", "amount": row.get("send_amount"), "details": f"To {row.get('receiver')}", "time": row.get("time")})
            elif kind == "merchant" and row.get("type") == "merchant" and row.get("contact") == contact:
                records.append({"type": "Merchant payment", "amount": row.get("amount"), "details": f"Code {row.get('merchant_code')}", "time": row.get("time")})
    records.sort(key=lambda row: row.get("time", ""), reverse=True)
    return render_template("Payment.html", records=records, customer=customer)


if __name__ == "__main__":
    app.run(debug=True)
