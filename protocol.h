#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <pthread.h>

/* ── message sizes ───────────────────────────────────────────── */
#define MAX_EXPR   256  //by client  buffer size
#define MAX_MSG    512  // by server  buffer size


//both must use same port and host 
#define TCP_PORT      5000   
#define TCP_HOST      "127.0.0.1"
// Pipes - both sides must use SAME pipe names                 
#define PIPE_REQ      "/tmp/calc_req.fifo"
#define PIPE_REP      "/tmp/calc_rep.fifo"
//both must use same shm name
#define SHM_NAME      "/calc_shm"       


#define LOG_FILE      "history.log"

//request format what client sends .
typedef struct {
    char expr[MAX_EXPR];  //4+2
} Request;


// Reply format - what server responds with
typedef struct {
    double result;
    int    error;        // sucess=0, err =1      
    char   message[MAX_MSG];  // "4+2=6"
} Reply;


typedef struct {
    pthread_mutex_t mutex;   // Process-shared mutex for synchronization     
    volatile int    req_ready;   // 1=client wrote request, 0=server read it  
    volatile int    rep_ready;   // 1=server wrote reply, 0=client read it  
    Request         req;         // The actual request data
    Reply           rep;          // The actual request data
} ShmBlock;

#endif
