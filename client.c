

#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>        
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <sys/mman.h>                       
#include <netinet/in.h>
#include <arpa/inet.h>

#include "protocol.h"

static void show_banner(const char *method)
{
    printf("\n");
    printf("----------------------------------------------\n");
    printf("   IPC Distributed Calculator  —  CLIENT    \n");
    printf("----------------------------------------------\n");
    printf("  IPC method - %s\n", method);
    printf("  command   : expression  |  history  |  quit\n");
    printf("  example   : 5 * 10   100 / 4   -3.5 + 7\n");
    printf("───────────────────────────────────────────────\n\n");
}

static void show_history(void)
{
    FILE *f = fopen(LOG_FILE, "r");
    if (!f) {
         printf("  (history.log not found)\n\n");
          return;
         }
    printf("\n── history.log ───────────────────────────────\n");
    
    //buffer to read the file
    char buf[512];
    //reads the file and prints the content
    while (fgets(buf, sizeof(buf), f)) fputs(buf, stdout);
    printf("──────────────────────────────────────────────\n\n");
    fclose(f);
}


static int ipc_pipe(const char *expr, Reply *rep)
{
    int wfd = open(PIPE_REQ, O_WRONLY);
    if (wfd < 0) {
        printf("  error: cannot reach server (pipe). "
               "Is ./server running?\n\n");
        return -1;
    }
    
    Request req;
    //clears the memory
    memset(&req, 0, sizeof(req));
    //copies the expression to the request
    strncpy(req.expr, expr, MAX_EXPR - 1);
    //writes the request to the pipe
    write(wfd, &req, sizeof(req));
    close(wfd);

    int rfd = open(PIPE_REP, O_RDONLY);
    if (rfd < 0) { 
        perror("open PIPE_REP");
         return -1;
         }
    //reads the reply from the pipe
    ssize_t n = read(rfd, rep, sizeof(*rep));
    close(rfd);
    //checks if the reply is valid
    return (n == (ssize_t)sizeof(*rep)) ? 0 : -1;
}

static int ipc_shm(const char *expr, Reply *rep)
{
  
    int fd = shm_open(SHM_NAME, O_RDWR, 0666);
    if (fd < 0) {
        printf("  [ERROR]: cannot open shared memory '%s'. "
               "Is ./server running?\n\n", SHM_NAME);
        return -1;
    }

    ShmBlock *shm = (ShmBlock *)mmap(NULL, sizeof(ShmBlock),
                                     PROT_READ | PROT_WRITE,
                                     MAP_SHARED, fd, 0);
    close(fd);  
    if (shm == MAP_FAILED) { perror("mmap"); return -1; }

    /* --- place the request --- */
    pthread_mutex_lock(&shm->mutex);
    strncpy(shm->req.expr, expr, MAX_EXPR - 1);
    shm->req.expr[MAX_EXPR - 1] = '\0';
    shm->req_ready = 1;
    shm->rep_ready = 0;
    pthread_mutex_unlock(&shm->mutex);

   
    int timeout_ms = 5000;
    while (timeout_ms > 0) {
        usleep(5000);          
        timeout_ms -= 5;
        if (shm->rep_ready)    
            break;
    }
    if (timeout_ms <= 0) {
        printf("  [error]: server timeout.\n\n");
        munmap(shm, sizeof(ShmBlock));
        return -1;
    }

    /* --- collect the reply --- */
    pthread_mutex_lock(&shm->mutex);
    *rep = shm->rep;
    shm->rep_ready = 0;
    pthread_mutex_unlock(&shm->mutex);

    munmap(shm, sizeof(ShmBlock));
    return 0;
}

/* ──socekt — TCP/IP on port 5000 ─────────────────── */
static int ipc_socket(const char *expr, Reply *rep)
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { perror("socket"); return -1; }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port   = htons(TCP_PORT);
    inet_pton(AF_INET, TCP_HOST, &addr.sin_addr);

    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        printf("  [ERROR]: cannot connect to %s:%d. "
               "Is ./server running?\n\n", TCP_HOST, TCP_PORT);
        close(fd); return -1;
    }

    Request req; 
    memset(&req, 0, sizeof(req));
    strncpy(req.expr, expr, MAX_EXPR - 1);
    send(fd, &req, sizeof(req), 0);

    ssize_t n = recv(fd, rep, sizeof(*rep), MSG_WAITALL);
    close(fd);
    return (n == (ssize_t)sizeof(*rep)) ? 0 : -1;
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr,
            "Usage: %s <pipe|shm|socket>\n"
            "  pipe   – named-pipe IPC\n"
            "  shm    – shared-memory + process-shared mutex\n"
            "  socket – TCP/IP socket (port %d)\n", argv[0], TCP_PORT);
        return 1;
    }

    int (*send_fn)(const char *, Reply *) = NULL;
    const char *mname = NULL;

    if      (!strcmp(argv[1], "pipe"))   { 
        send_fn = ipc_pipe;   mname = "PIPE"; 
      }
    else if (!strcmp(argv[1], "shm"))    {
         send_fn = ipc_shm;    mname = "SHM";
            }
    else if (!strcmp(argv[1], "socket")) { 
        send_fn = ipc_socket; mname = "SOCKET";
     }
    else {
        fprintf(stderr, "Unknown method: %s\n", argv[1]);
        return 1;
    }

    show_banner(mname);

    char line[MAX_EXPR];

    while (1) {
        printf("calc> ");
        fflush(stdout);

        if (!fgets(line, sizeof(line), stdin)) { printf("\n"); break; }
        line[strcspn(line, "\r\n")] = '\0';
        if (!line[0]) continue;

        if (!strcmp(line, "quit") || !strcmp(line, "exit")) break;
        if (!strcmp(line, "history")) { show_history(); continue; }
        if (!strcmp(line, "help")) {
            printf("  expr    e.g.  5 + 3   10/4   -2.5 * 8\n");
            printf("  history   print history.log\n");
            printf("  quit      exit\n\n");
            continue;
        }

        Reply rep;
        if (send_fn(line, &rep) != 0) continue;

        if (rep.error)
            printf("  error  %s\n\n", rep.message);
        else
            printf("  ok  %s\n\n", rep.message);
    }

    printf("Endy!\n");
    return 0;
}
