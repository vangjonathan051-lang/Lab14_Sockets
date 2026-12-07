/**********************************************
*  Filename: Server.c
*  Description: TCP banking server 
*  Author: Jonathan Vang
*  Date: 12/5/2026
*  Note: gcc -o Server Server.c
*        ./Server
*        ./Client
***********************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/ip.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

// define some constants
#define MAX 256
#define SERVER_HOST "localhost"
#define SERVER_IP "127.0.0.1" //"127.0.0.1" $hostname -I
#define BUFFER 256
#define SERVER_PORT 8080
#define MAX_ACCOUNTS 100
#define INITIAL_BALANCE 1000.00
#define LOG_FILE "transaction_log.txt"
#define ACCOUNTS_FILE "accounts.txt" 

// bank account structure
struct account
{
  int id;
  double balance;
};

// Global variables for the server program
char line[BUFFER];
struct sockaddr_in server_addr, client_addr;
int mysock, csock, r, n;
socklen_t len;
struct account accounts[MAX_ACCOUNTS];
int num_accounts = 0;

// Function prototypes for the server program
int server_init();
struct account *get_account(int id);
void log_txn(int acct, const char *msg);
void save_accounts();
void load_accounts();
int handle_request(const char *req, char *reply);

// Main function for the server program
int main (void)
{
  char line[MAX], reply[MAX];
  server_init();
  load_accounts();
  while (1) // loops while finding a client request and accepting connection
  {
    printf("server: accepting new connection ...\n");
    len = sizeof(client_addr);
    csock = accept(mysock, (struct sockaddr *)&client_addr, &len);
    if (csock < 0)
    {
      printf("server accept error \n");
      continue;
    }
    printf("server accepted a client connection from \n");
    printf("Client: IP= %s port=%d \n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

    // Handle client requests in a loop until client disconnects
    while(1)
    {
      //n = read(csock, line, MAX);
      n = recvfrom(csock, line, MAX, MSG_WAITALL, NULL, NULL); // wait for a full MAX bytes
      if (n <= 0)
      {
        printf("server client died, disconnecting\n");
        close(csock);
        break;
      }
      // show the request received from the client
      printf("server read %s\n", line);
      // banking transaction
      r = handle_request(line, reply);
      // write back to client
      //n = write(csock, reply, MAX);
      n = sendto(csock, reply, MAX, 0, (struct sockaddr *)&client_addr, sizeof(client_addr));
      printf("server wrote %s\n", reply);
      if (r == 1) // client entered exit
      {
        close(csock);
        close(mysock);
        return 0;
      }
    }
  }
  return 0;
}

// Initialize the server socket and set it up for listening
int server_init()
{
  printf("create stream socket\n");
  mysock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (mysock < 0)
  {
    printf("socket call failed\n");
    exit(1);
  }
  int opt = 1;
  setsockopt(mysock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)); // allow quick restart
  printf("fill server address with host IP and Port number\n");
  server_addr.sin_family = AF_INET;
  //inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr);
  server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
  server_addr.sin_port = htons(SERVER_PORT);
  printf("bind the socket\n");
  r = bind(mysock, (struct sockaddr*)&server_addr, sizeof(server_addr));
  if (r<0)
  {
    printf("bind failed\n");
    exit(1);
  }
  printf("server is listening  ...\n");
  listen(mysock, 5); // queue length of 5
  printf("Server listening on port %d\n", SERVER_PORT);
  printf("server init done\n");
  return 0;
}

// find an account, creating it with the starting balance if it is new
struct account *get_account(int id)
{
  int i;
  for (i = 0; i < num_accounts; i++)
  {
    if (accounts[i].id == id) return &accounts[i];
  }
  if (num_accounts >= MAX_ACCOUNTS) return NULL;
  accounts[num_accounts].id = id;
  accounts[num_accounts].balance = INITIAL_BALANCE;
  return &accounts[num_accounts++];
}

// load accounts from a file
void load_accounts()
{
  FILE *f = fopen(ACCOUNTS_FILE, "r");
  int id;
  double balance;
  if (f == NULL) return;
  num_accounts = 0;
  while (fscanf(f, "%d %lf", &accounts[num_accounts].id, &accounts[num_accounts].balance) == 2)
  {
    num_accounts++;
    accounts[num_accounts].id = id;
    accounts[num_accounts].balance = balance;
    if (num_accounts >= MAX_ACCOUNTS) break;
  }
  fclose(f);
  printf("Loaded %d accounts from file\n", num_accounts);
}

// save accounts to a file
void save_accounts()
{
  FILE *f = fopen(ACCOUNTS_FILE, "w");
  if (f == NULL) return;
  for (int i = 0; i < num_accounts; i++)
  {
    fprintf(f, "%d %.2f\n", accounts[i].id, accounts[i].balance);
  }
  fclose(f);
  printf("Saved %d accounts to file\n", num_accounts);
}

// append a timestamped entry to the transaction log
void log_txn(int acct, const char *msg)
{
  FILE *f = fopen(LOG_FILE, "a");
  if (f == NULL)
  {
    printf("could not open log file\n");
    return;
  }
  time_t now = time(NULL);
  fprintf(f, "%s - Account: %d - %s\n", ctime(&now), acct, msg); // ctime ends with \n
  fclose(f);
}

// request is "<account> <command> [amount]"; returns 1 if client wants to exit
int handle_request(const char *req, char *reply)
{
  int id, count;
  char cmd[32] = "";
  char logmsg[BUFFER];
  double amount = 0;
  struct account *a;

  count = sscanf(req, "%d %31s %lf", &id, cmd, &amount);
  if (count < 2)
  {
    snprintf(reply, MAX, "Error: malformed request");
    return 0;
  }
  if (!strcmp(cmd, "exit"))
  {
    snprintf(reply, MAX, "Goodbye");
    log_txn(id, "Session ended (exit).");
    return 1;
  }
  a = get_account(id);
  if (a == NULL)
  {
    snprintf(reply, MAX, "Error: server account table full");
    return 0;
  }
  if (!strcmp(cmd, "balance"))
  {
    snprintf(reply, MAX, "Current balance: $%.2f", a->balance);
    snprintf(logmsg, BUFFER, "Balance inquiry. Balance: $%.2f", a->balance);
  }
  else if (!strcmp(cmd, "deposit") || !strcmp(cmd, "withdraw"))
  {
    if (count < 3 || amount <= 0)
    {
      snprintf(reply, MAX, "Error: %s requires a positive amount", cmd);
      return 0;
    }
    if (!strcmp(cmd, "deposit"))
    {
      a->balance += amount;
      snprintf(reply, MAX, "Deposit of $%.2f successful. New balance: $%.2f", amount, a->balance);
      snprintf(logmsg, BUFFER, "Deposit of $%.2f successful. New balance: $%.2f", amount, a->balance);
    }
    else if (amount > a->balance)
    {
      snprintf(reply, MAX, "Withdrawal of $%.2f DENIED: insufficient funds. Balance: $%.2f", amount, a->balance);
      snprintf(logmsg, BUFFER, "Withdrawal of $%.2f denied (insufficient funds). Balance: $%.2f", amount, a->balance);
    }
    else
    {
      a->balance -= amount;
      snprintf(reply, MAX, "Withdrawal of $%.2f successful. New balance: $%.2f", amount, a->balance);
      snprintf(logmsg, BUFFER, "Withdrawal of $%.2f successful. New balance: $%.2f", amount, a->balance);
    }
  }
  else
  {
    snprintf(reply, MAX, "Error: unknown command '%s'", cmd);
    return 0;
  }
  log_txn(id, logmsg);
  save_accounts();
  return 0;
}
