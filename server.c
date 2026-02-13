
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <time.h>

/* IPC headers */
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <sys/mman.h>       /* shm_open, mmap, munmap          */
#include <netinet/in.h>     /* sockaddr_in, INADDR_ANY          */
#include <arpa/inet.h>      /* htons, htonl                     */

#include "protocol.h"
#include "calc.h"
#include "logger.h"

//global shutdown flags
static volatile int g_running = 1;
static void handle_sig(int s) { (void)s; g_running = 0; }

static pthread_mutex_t print_lock = PTHREAD_MUTEX_INITIALIZER;

static void server_print(const char *tag, const char *expr, const Reply *rep)
{
    pthread_mutex_lock(&print_lock);
    if (rep->error)
        printf("[%s] %-28s => %s\n", tag, expr, rep->message);
    else
        printf("[%s] %-28s => %.10g\n", tag, expr, rep->result);
    fflush(stdout);
    pthread_mutex_unlock(&print_lock);
}

//thread pipe
static void *thread_pipe(void *arg)
{
    (void)arg;

    unlink(PIPE_REQ); unlink(PIPE_REP);
    if (mkfifo(PIPE_REQ, 0666) < 0 || mkfifo(PIPE_REP, 0666) < 0) {
        perror("[pipe] mkfifo"); return NULL;
    }
    printf("[PIPE]  Ready on %s / %s\n", PIPE_REQ, PIPE_REP);

    while (g_running) {
        int rfd = open(PIPE_REQ, O_RDONLY | O_NONBLOCK);
        if (rfd < 0) { usleep(100000); continue; }

        int flags = fcntl(rfd, F_GETFL);
        fcntl(rfd, F_SETFL, flags & ~O_NONBLOCK);

        Request req;
        ssize_t n = read(rfd, &req, sizeof(req));
        close(rfd);
        if (n != (ssize_t)sizeof(req)) continue;

        Reply rep;
        calc_evaluate(req.expr, &rep);
        log_entry("PIPE", req.expr, &rep);
        server_print("PIPE", req.expr, &rep);

        int wfd = open(PIPE_REP, O_WRONLY);
        if (wfd >= 0) { write(wfd, &rep, sizeof(rep)); close(wfd); }
    }

    unlink(PIPE_REQ); unlink(PIPE_REP);
    printf("[PIPE]  Shutdown.\n");
    return NULL;
}

//shm thread
static void *thread_shm(void *arg)
{
    (void)arg;

   
    shm_unlink(SHM_NAME);   /* remove stale segment if any */

    int fd = shm_open(SHM_NAME, O_CREAT | O_EXCL | O_RDWR, 0666);
    if (fd < 0) { perror("[SHM ] shm_open"); return NULL; }

    if (ftruncate(fd, sizeof(ShmBlock)) < 0) {
        perror("[SHM ] ftruncate"); close(fd); return NULL;
    }

    ShmBlock *shm = (ShmBlock *)mmap(NULL, sizeof(ShmBlock),
                                     PROT_READ | PROT_WRITE,
                                     MAP_SHARED, fd, 0);
    close(fd); //not needed after map

    if (shm == MAP_FAILED) { perror("[SHM ] mmap"); return NULL; }

  
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);
    pthread_mutex_init(&shm->mutex, &attr);
    pthread_mutexattr_destroy(&attr);

    shm->req_ready = 0;
    shm->rep_ready = 0;

    printf("[SHM ]  Ready (POSIX shm: %s, mmap)\n", SHM_NAME);

    
    while (g_running) {
        pthread_mutex_lock(&shm->mutex);

        if (shm->req_ready) {
           
            char expr[MAX_EXPR];
            strncpy(expr, shm->req.expr, MAX_EXPR - 1);
            expr[MAX_EXPR - 1] = '\0';

            Reply rep;
            calc_evaluate(expr, &rep);

            shm->rep       = rep;
            shm->req_ready = 0;
            shm->rep_ready = 1;

            pthread_mutex_unlock(&shm->mutex);

            log_entry("SHM", expr, &rep);
            server_print("SHM ", expr, &rep);
        } else {
            pthread_mutex_unlock(&shm->mutex);
            usleep(5000);  
        }
    }

 
    pthread_mutex_destroy(&shm->mutex);
    munmap(shm, sizeof(ShmBlock));
    shm_unlink(SHM_NAME);
    printf("[SHM ]  Shutdown.\n");
    return NULL;
}

//thread tcp ip

static void *thread_socket(void *arg)
{
    (void)arg;

    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) { perror("[SOCK] socket"); return NULL; }

    /* Allow quick restart after ctrl+ c */
    int yes = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port        = htons(TCP_PORT);

    if (bind(srv, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("[SOCK] bind"); close(srv); return NULL;
    }
    listen(srv, 16);
    fcntl(srv, F_SETFL, O_NONBLOCK);

    printf("[SOCK]  Ready on TCP 0.0.0.0:%d\n", TCP_PORT);

    while (g_running) {
        int cli = accept(srv, NULL, NULL);
        if (cli < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                usleep(50000); continue;
            }
            if (errno == EINTR) break;
            perror("[SOCK] accept"); break;
        }

        Request req;
        ssize_t n = recv(cli, &req, sizeof(req), MSG_WAITALL);
        if (n == (ssize_t)sizeof(req)) {
            Reply rep;
            calc_evaluate(req.expr, &rep);
            log_entry("SOCKET", req.expr, &rep);
            server_print("SOCK", req.expr, &rep);
            send(cli, &rep, sizeof(rep), 0);
        }
        close(cli);
    }

    close(srv);
    printf("Sock  Shutdown.\n");
    return NULL;
}

int main(void)
{
    signal(SIGINT,  handle_sig);
    signal(SIGTERM, handle_sig);
    signal(SIGPIPE, SIG_IGN);

    log_init();

    printf("\n");
     printf("\n");
    printf("  IPC Distributed Calculator  —  SERVER    \n");
    printf("  three IPC channels active simultaneously  \n");
    printf("_____________________________________________________\n\n");

    pthread_t t_pipe, t_shm, t_sock;
    pthread_create(&t_pipe, NULL, thread_pipe,   NULL);
    pthread_create(&t_shm,  NULL, thread_shm,    NULL);
    pthread_create(&t_sock, NULL, thread_socket, NULL);

    printf("\n press ctrl+c to stop.\n\n");

    while (g_running) sleep(1);

    printf("\nShutting down...\n");
    pthread_join(t_pipe, NULL);
    pthread_join(t_shm,  NULL);
    pthread_join(t_sock, NULL);

    log_close();
    printf("sever cleanly exited\n");
    return 0;
}
