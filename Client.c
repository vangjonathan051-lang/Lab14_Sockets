/**********************************************
*  Filename: Client.c
*  Description: TCP banking client 
*  Author: Jonathan Vang
*  Date: 12/5/2026
*  Note: gcc -o Client Client.c
*        ./Server
*        ./Client
***********************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/ip.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

// define some constants
#define MAX 256
#define SERVER_HOST "localhost"
#define SERVER_IP "127.0.0.1" //"192.168.24.27" //"127.0.0.1" $hostname -I
#define BUFLEN 256
#define SERVER_PORT 8080

char line[BUFLEN];
struct sockaddr_in server_addr;
int sock, r;

int client_init();

int main (void)
{
  int n, acct;
  double amount;
  char line[MAX], ans[MAX], cmd[32] = "";
  char req[MAX];

  client_init();

  printf("Enter account number: ");
  bzero(line, MAX);
  if (fgets(line, MAX, stdin) == NULL || sscanf(line, "%d", &acct) != 1)
  {
    printf("invalid account number\n");
    close(sock);
    return 1;
  }

  while (strcmp(cmd,"exit")) // processing loop
  {
    printf("Enter command (withdraw <amount>, deposit <amount>, balance, exit): ");
    bzero(line, MAX);
    bzero(cmd, sizeof(cmd));
    amount = 0;
    if (fgets(line, MAX, stdin) == NULL) strcpy(line, "exit"); // end of input acts like exit
    if (sscanf(line, "%31s %lf", cmd, &amount) < 1) continue; // blank line, ask again

    // build the request: "<account> <command> [amount]"
    bzero(req, MAX);
    if (!strcmp(cmd, "exit") || !strcmp(cmd, "balance"))
      snprintf(req, MAX, "%d %s", acct, cmd);
    else
      snprintf(req, MAX, "%d %s %.2f", acct, cmd, amount);

    n = write(sock, req, MAX);
    bzero(ans, MAX);
    n = recv(sock, ans, MAX, MSG_WAITALL); // wait for a full MAX bytes
    if (n <= 0)
    {
      printf("server closed the connection\n");
      break;
    }
    printf("Server response: %s\n", ans);
  }

  close(sock);
  return 0;
}

int client_init()
{
  printf("create stream socket\n");
  sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (sock < 0)
  {
    printf("socket call failed\n");
    exit(1);
  }
  printf("fill server address with host IP and Port number\n");
  server_addr.sin_family = AF_INET;
  inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr);
  //server_addr.sin_addr.s_addr = htonl(INADDR_ANY);//**********
  server_addr.sin_port = htons(SERVER_PORT);
  printf("connect to server\n");
  r = connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr));
  if (r<0)
  {
    printf("connect failed\n");
    exit(1);
  }
  printf("connected ok  ...\n");
  printf("client init done\n");
  return 0;
}
