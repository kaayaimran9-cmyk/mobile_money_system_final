import json
import datetime
from functions import *

now = datetime.datetime.now()



class Customer:
    def __init__ (self,first_name,last_name,date_of_birth,gender,address):
        
        self.first_name = first_name
        self.last_name = last_name
        self.date_of_birth = date_of_birth
        self.gender = gender
        self.address = address


class Account:
    def __init__(self,first_name,last_name,contact,pin,):
        self.first_name = first_name
        self.last_name = last_name
        self.contact = contact
        self._balance:int = 0
        self.pin = pin
        

    
    def set_balance(self):

        

        for key, value in account_data.items():
        
            if self.first_name == value["customer"]:

               self._balance = value["account_balance"]

               return self._balance  
   

class Transaction:

    
    def __init__(self,contact,type,amount):

        self.contact = contact
        self.type = type
        self.__transaction_id = "none"
        self.amount:int = amount 
        time = now
        
    
    
    def get_balance(self):

        for key, value in account_data.items():

            if self.contact == value["contact"]:

                self._balance = value["account_balance"]

                return self._balance 

    
    def update_balance(self, amount):

       pass

    
    def set_transaction_id(self):

        pass

    
    
        



class Money_transfer(Transaction):
    def __init__(self,contact,type,amount,transfer_amount,receiver_contact,pin):
        super().__init__(contact,type,amount)
        self.transfer_amount = transfer_amount
        self.receiver_contact = receiver_contact
        self.pin = pin   


    def update_balance(self, amount):

        if amount <= self._balance and amount > 0:
        
            for key, value in account_data.items():
        
                if self.contact == value["contact"]:
        
                    value["account_balance"] -= amount 
                    update_account_data() 
         
    def update_receiver_balance(self,amount):  

        if amount <= self._balance and amount > 0:
                
            for key, value in account_data.items():
        
                if self.receiver_contact == value["contact"]:
        
                    value["account_balance"] += amount 
                    update_account_data() 


    def set_transaction_id(self):

        if self.transfer_amount <= self._balance and self.transfer_amount > 0:

            return f"success, sent ugx {self.transfer_amount} to {self.receiver_contact} at {now} "
        else:
            return f"Sending  of ugx {self.transfer_amount} failed at {now}" 



 

class Deposit(Transaction):
    def __init__(self,contact,type,amount,deposit_amount):

        super().__init__(contact,type,amount)
        self.deposit_amount:int = deposit_amount 


    def update_balance(self,amount):
        if amount > 0:
            
            for key, value in account_data.items():
        
                if self.contact == value["contact"]:
        
                    value["account_balance"] += amount 
                    update_account_data()   


    def set_transaction_id(self):
        
        if self.deposit_amount > 0:
        
            return f"success, deposited ugx {self.deposit_amount} at {now} "
        else:
            return f"Deposit of ugx {self.deposit_amount} failed at {now}"    

  


class Withdraw(Transaction):
    def __init__(self, contact, type, transaction_amount, withdraw_amount, account):
        super().__init__(contact, type, transaction_amount)
        self.withdraw_amount = withdraw_amount
        
        self.account = account
        self.pin = self.account.pin

    def update_balance(self, withdraw_amount):
        if withdraw_amount > 0 and withdraw_amount <= self.account._balance:
            self.account._balance -= withdraw_amount

            for key, value in account_data.items():
                if self.contact == value["contact"]:
                    value["account_balance"] = self.account._balance #assign new balanace
                    print()
                    print(f"your new balance is ugx {value['account_balance']}")
                    update_account_data()
                    break

    def set_transaction_id(self):
        if 0 < self.withdraw_amount <= self.account._balance:

            return f"success, withdrawn ugx {self.withdraw_amount} at {now}"
        return f"withdraw of ugx {self.withdraw_amount} failed at {now} due to insufficient balance"
        
    


   
       

class Merchant:
    def __init__(self, merchant_code, account):
        self.merchant_code = merchant_code
        self.account = account

    def update_acc_bal(self, amount, pin): #amount is standing for amount you are paying on the merchant
        if pin != self.account.pin:
            print("pin doesn't match")

        elif amount <= 0:
            print("amount must be greater than zero")

        elif amount > self.account._balance:
            print("insufficient balance")

        else:
            #look for the right person in the json and update their balance
            self.account._balance -= amount
            for details in account_data.values():
                if details["contact"] == self.account.contact:   #using the contact to verify
                    details["account_balance"] = self.account._balance
                    print(f"payment of ugx {amount} to merchant successfull")
                    update_account_data()
                    break
            
        

class Payment(Transaction):


    def __init__(self, account, type, amount, customer):
        super().__init__(account.contact, type, amount)
        self.account = account
        self.customer = customer

    #prints all your transactions made
    def get_payments(self):
        print(f"TYPE: {self.type}")

        found_payment = False

        if self.type == "deposit":
            for record in deposit_data.values():
                if record["contact"] == self.account.contact: #contact acts as a unique identifier for each customer
                    print(f"\tAMOUNT: UGX {record['deposit_amount']}")
                    print(f"\tTIME: {record['time']}")

                    found_payment = True 
                    

        elif self.type == "withdraw":
            for record in withdraw_data.values():
                if record["contact"] == self.account.contact:
                    print(f"\tAMOUNT: UGX {record['withdraw_amount']}")
                    print(f"\tTIME: {record['time']}")

                    found_payment = True

        elif self.type == "send":
            for record in Money_transfer_data.values():
                if record["sender"] == self.account.contact:
                    print(f"\tAMOUNT: UGX {record['send_amount']}")
                    print(f"\tTIME: {record['time']}")

                    found_payment = True

        elif self.type == "merchant":
            for record in transaction_data.values():
                if record.get("type") == "merchant" and record.get("contact") == self.account.contact:
                    print(f"\tMERCHANT CODE: {record['merchant_code']}")
                    print(f"\tAMOUNT: UGX {record['amount']}")
                    print(f"\tTIME: {record['time']}")

                    found_payment = True

        #if no tranasactions made
        if found_payment == False:
            print("\tNo transactions yet")
