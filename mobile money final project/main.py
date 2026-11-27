



from functions import *
import datetime

from classes import Customer,Account,Transaction,Money_transfer,Deposit,Withdraw,Merchant,Payment

now = datetime.datetime.now()



#program starts


print("---WELCOME--TO--MOBILE MONEY------")
print()

print("Menu:")
print()
print("1.Register customer")
print("2.Register account")
print("3.Login")
print("4.exit")


print()

option = input("enter option: ")




if option == "1":

    #CUSTOMER
    print("CUSTOMER")
    while True:
        
    
        first_name = input("enter first-name: ") 
        last_name = input("enter last-name: ")
        print()
        date_of_birth = input("enter date-of-birth: ")
        gender = input("enter your gender: ")
        address = input("enter address: ")

        customer_instance = Customer(first_name,last_name,date_of_birth,gender,address,)

        dictionary = {
        "first_name": first_name,
        "last_name": last_name,
        "date_of_birth": date_of_birth,
        "gender": gender,
        "address": address


    }

        ID = f"Customer_ {len(customer_data) + 1:003} "
        customer_data[ID] = dictionary

        update_customer_data()

        print()
        more = input("Are you still registering(y/n): ").lower().strip()

        if more == "y" or more == "yes":
            continue

        else:

            break


elif option == "2":

    #ACCOUNT
    print("ACCOUNT")

    is_running = True
    
    while is_running:

        first_name = input("enter first name: ")
        last_name = input("enter last name: ")


        for key,value in customer_data.items():

            if first_name == value["first_name"] and last_name == value["last_name"]:

                date_of_birth = value["date_of_birth"]
                gender = value["gender"]
                address = value["address"]
                contact = input("enter contact: ")
                pin = input("enter pin: ")


            
                
                customer = Account(first_name,last_name,contact,pin)
            
                customer.set_balance()
            
            
                dictionary = {
                    "contact": contact,
                    "customer": last_name,
                    "pin": pin,
                    "account_balance": 0
                }
            
                ID = f"Customer_ {len(account_data) + 1:003} "
            
                account_data[ID] = dictionary
            
                update_account_data()
            
                print()

                is_running = False

                break
                


        else:

            print("details incorrect, first register as a customer...")

            is_running = False

            break


elif option =="3":

    
    login_pin = input("enter pin to continue: ")


    



    for key, value in account_data.items():

        #get contact
        login_contact = value["contact"]

        #get account balance


        account_balance = value["account_balance"]

        if login_pin == value["pin"]:
            #get name
            name = value["customer"]


  



            print()
            print("WELCOME TO MOBILE MONEY")

            print(f"CURRENT USER: {name.upper()}")

            print()


            
            
            print("1.send money")
            print("2.Deposit")
            print("3.Withdraw")
            print("4.Merchant")
            print("5.Payment")
            print("6.exit")
            
            print()
            
            option = input("enter option: ").strip()
            

            
            
 
                    
            if option == "1":
            
                #MONEY TRANSFER
                print("TRANSFER")

                is_running = True
            
                while is_running:
            
                    transfer_amount = int(input("enter amount: "))

                    if transfer_amount > 0:

            
                        receiver_contact = input("enter receiving number: ")

                        if receiver_contact == login_contact:
                            print ("can't send to yourself")

                            is_running = False

                            break
                        else:

                            for key, value in account_data.items():

                                if receiver_contact == value["contact"]:



                                    pin = input("enter pin: ")

                                    if pin == login_pin:

                                    
                            
                                        customer = Money_transfer(login_contact,"send",transfer_amount,transfer_amount,receiver_contact,pin)

                                        customer.get_balance()
                                        customer.update_balance(transfer_amount)
                                        customer.update_receiver_balance(transfer_amount)
                                        status = customer.set_transaction_id()
                                
                                        dictionary = {
                                            "send_amount":transfer_amount,
                                            "receiver": receiver_contact,
                                            "sender": login_contact,
                                            "time":str(now)
                                        }
                                
                                        ID = f"Money_transfer_ {len(Money_transfer_data) + 1:003} "
                                
                                        Money_transfer_data[ID] = dictionary
                                
                                        update_money_transfer_data()
                                
                                        print()
                                        print(status)
                                        
                                        is_running = False
                                        break

                                    else:

                                        is_running = False
                                        print("pin doesn't match")

                                        break

                            else:

                                is_running = False

                                print("contact doesn't exist")
                                break
            
                  
            
            
            elif option == "2":
            
                #DEPOSIT
                print("DEPOSIT")

                is_running = True
            
            
                while is_running:

                    deposit_amount = int(input("enter amount: "))
            
                    customer = Deposit(login_contact,"deposit",deposit_amount,deposit_amount)

                    customer.get_balance()
                    customer.update_balance(deposit_amount)
                    customer.set_transaction_id()



                    status = customer.set_transaction_id()
            
                    dictionary = {
            
                        "contact":login_contact,
                        "deposit_amount":deposit_amount,
                        "time": str(now)
                        
                        
                        
                    }
            
            
                    ID = f"Deposit_ {len(deposit_data) + 1:003} "
            
                    deposit_data[ID] = dictionary
            
                    update_deposit_data()
            
                    print()

                    print(status)
                    more = input("Are you still depositing(y/n): ").lower().strip()
            
                    if more == "y" or more == "yes":
                        continue

                    else:

                        
                        is_running = False
                        break
            
                    
            elif option == "3":
            
                #WIHDRAW
                print("WITHDRAW")
            
            
            
                while True:
            
                    
                    withdraw_amount = int(input("enter amount:"))
                    pin = input("enter pin: ")

                    if pin == login_pin:
                        account = Account(name, "", login_contact, login_pin)
                        account.set_balance()

                        
                        withdrawal = Withdraw(
                            login_contact,
                            "withdraw",
                            withdraw_amount,
                            withdraw_amount,
                            account,
                        )
                        status = withdrawal.set_transaction_id()

                        if status.startswith("success"):
                            withdrawal.update_balance(withdraw_amount)
                        
                            dictionary ={

                                "contact": login_contact,
                                "withdraw_amount": withdraw_amount,
                                "time": str(now)
                            
                            }
                
                            ID = f"Withdraw_ {len(withdraw_data) + 1:003} "
                
                            withdraw_data[ID] = dictionary
                
                            update_withdraw_data()
                
                        print()

                        print(status)
                        more = input("make another withdraw ? (y/n): ").lower().strip()
                
                        if more == "y" or more == "yes":
                            continue

                        else:

                            break

                    else:

                        print()

                        print("pin doesn't match")
                        break
            
                  
            
            
            elif option == "4":
                print("MERCHANT PAYMENT")

                
                merchant_code = input("enter merchant code: ")
                account = Account(name, "", login_contact, login_pin)
                account.set_balance()
                merchant = Merchant(merchant_code, account)

                amount = int(input("enter amount: "))
                pin = input("enter pin: ")


                merchant.update_acc_bal(amount, pin)


                transaction_id = f"Merchant_payment_{len(transaction_data) + 1:03}"
                transaction_data[transaction_id] = {
                    "type": "merchant",
                    "contact": login_contact,
                    "merchant_code": merchant_code,
                    "amount": amount,
                    "time": str(now),
                }
                update_transaction_data()
                
                
            
                   
            elif option == "5":
                #payment
                #print("PAYMENT")

                print("TRANSACTIONS MADE ON THIS ACCOUNT")
                print()


                

                # Find the customer details that match this account.

                customer_details = None

                for details in customer_data.values():
                    if details["last_name"] == name:  #login name
                        customer_details = details
                        break

                if customer_details is None:
                    print("Customer details could not be found for this account.")
                else:
                    customer = Customer(
                        customer_details["first_name"],
                        customer_details["last_name"],
                        customer_details["date_of_birth"],
                        customer_details["gender"],
                        customer_details["address"],
                    )
                    print(f"RECENT PAYMENTS FOR {customer.first_name} {customer.last_name}")


                    payment_account = Account(name, "", login_contact, login_pin)

                    #deposit
                    deposit_payment = Payment(payment_account, "deposit", 0, customer)
                    deposit_payment.get_payments()

                    #withdraw
                    withdraw_payment = Payment(payment_account, "withdraw", 0, customer)
                    withdraw_payment.get_payments()

                    #send
                    transfer_payment = Payment(payment_account, "send", 0, customer)
                    transfer_payment.get_payments()

                    #merchant
                    merchant_payment = Payment(payment_account, "merchant", 0, customer)
                    merchant_payment.get_payments()
      
            
            elif option == "6":
                print("bye")
                pass
            
            else:
                print("invalid option, sir/madam")
            
        


            #end here
            break

    else:
        print()
        print("WRONG PIN...")
        


elif option == "4":
    

    print("bye")

    pass

else:

    print()

    print("option is invalid")





