#include <netinet/in.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <arpa/inet.h>
#include <syslog.h>
#include <unistd.h>
#include <signal.h>

static volatile sig_atomic_t caught_signal = 0;
static void signal_handler(int signo) { caught_signal = 1; }

int main(int argc, char *argv[]) {
  
  int daemon_mode = 0;
  if ((argc == 2) && (strcmp((argv[1]), "-d")) == 0) {          // check if daemon mode
    daemon_mode = 1;
  }


  openlog(NULL, 0, LOG_USER);

  struct sigaction sa = {0};
  sa.sa_handler = signal_handler;
  sigaction(SIGINT, &sa, NULL);
  sigaction(SIGTERM, &sa, NULL);

  int domain = AF_INET;                                  // IPv4
  int type = SOCK_STREAM;                                 // TCP
  int protocol = 0;                                       // default

  int sockfd = socket(domain, type, protocol);        // first step of creating the socket using socket()
  if (sockfd == -1) { 
    printf("socket() failed: %d\n", errno);
    return -1;
  }

  int opt = 1;
  if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
    printf("setsockopt() failed: %d\n", errno);
    return -1;
  }

  struct sockaddr_in addr = {0};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(9000); 
  addr.sin_addr.s_addr = htonl(INADDR_ANY);

  int bind_retval = bind(sockfd, (struct sockaddr *)&addr, sizeof(addr));   // next step, bind() 
  if (bind_retval == -1) {
    printf("bind() failed: %d\n", errno);
    return -1;
  }

  if (daemon_mode) {
    pid_t pid = fork();
    if (pid == -1) {
      printf("fork error: %d", errno);
      return -1;
    }
    if (pid > 0) {          // this is the parent
      exit(0);              // give shell its prompt back
    }
  }

  int listen_retval = listen(sockfd, SOMAXCONN);                            // next step, listen()
  if (listen_retval == -1) {
    printf("listen() failed: %d\n", errno);
    return -1;
  }
  

  while (!caught_signal) {

    struct sockaddr_in client;
    socklen_t len = sizeof(client);
    int acceptedfd = accept(sockfd, (struct sockaddr *)&client, &len);        // final step - accept(), returns acceptedfd descriptor
    if (acceptedfd == -1) {
      if (errno != EINTR) {
        printf("accept() failed: %d\n", errno);
      }  
      continue;
    }


    char ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &client.sin_addr, ip, sizeof(ip));
    printf("Accepted connection from %s\n", ip);
    syslog(LOG_INFO, "Accepted connection from %s", ip);

    ssize_t n;
    char buf[1024];                           // fixed "receive buffer"
    char *packet_buf = NULL;
    size_t packet_buf_len = 0;
    while ((n = recv(acceptedfd, buf, sizeof(buf), 0)) > 0) {
      
      char *tmp = realloc(packet_buf, packet_buf_len + n);
      if (tmp == NULL) {
        syslog(LOG_ERR, "realloc failed");
        free(packet_buf);
        packet_buf = NULL;
        packet_buf_len = 0;
        continue;                     // drop this packet, but keep the connection
      }

      packet_buf = tmp;

      memcpy(packet_buf + packet_buf_len, buf, n);

      packet_buf_len += n;
     
      size_t start = 0;
      for (size_t i = 0; i < packet_buf_len; i++) {
          if (packet_buf[i] == '\n') {
            size_t pkt_len = i - start + 1;

            FILE *file_ptr = fopen("/var/tmp/aesdsocketdata", "a");
            if (file_ptr == NULL) {
              printf("file open failed: %d\n", errno);
              break;

            }

            fwrite(packet_buf + start, 1, pkt_len, file_ptr);
            fclose(file_ptr);

            FILE *send_ptr = fopen("/var/tmp/aesdsocketdata", "r");
            if (send_ptr == NULL) {
              printf("file open for read failed: %d\n", errno);
              break;
            }
            char send_buf[1024];
            size_t nread;
            while ((nread = fread(send_buf, 1, sizeof(send_buf), send_ptr)) > 0 ) {
              send(acceptedfd, send_buf, nread, 0);
            }
            fclose(send_ptr);

            start = i + 1;
          }
      }
      memmove(packet_buf, packet_buf + start, packet_buf_len - start);
      packet_buf_len -= start;
    }
    syslog(LOG_INFO, "Closed connection from %s", ip);
    close(acceptedfd);
    free(packet_buf);
  }

  syslog(LOG_INFO, "Caught signal, exiting");
  close(sockfd);
  remove("/var/tmp/aesdsocketdata");
  closelog();

  return 0;
}
