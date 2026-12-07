# Lab14_Sockets
A client/server banking application using TCP sockets in C.

Build
make
Run (two terminals)
./Server          # terminal 1 (listens on port 8080)
./Client          # terminal 2 (connects to 127.0.0.1)
Client commands

withdraw <amount>, deposit <amount>, balance, exit

The client first asks for an account number. Any new account starts with $1000.00. Balances are saved to accounts.txt after every transaction and reloaded when the server starts, so they persist between runs. To connect to another machine, edit SERVER_IP in Client.c.

Protocol

Each request is one text line: <account> <command> [amount]\n. The server replies with one text line. Withdrawals larger than the balance are denied.

Transaction log

The server appends every transaction to transaction_log.txt: timestamp, account, action, amount, and resulting balance.

Termination

Entering exit at the client ends both the client and the server.