#include "threading.h"
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

// Optional: use these functions to add debug or error prints to your application
#define DEBUG_LOG(msg,...)
//#define DEBUG_LOG(msg,...) printf("threading: " msg "\n" , ##__VA_ARGS__)
#define ERROR_LOG(msg,...) printf("threading ERROR: " msg "\n" , ##__VA_ARGS__)

int msleep (int msec){
      struct timespec ts;
      int res;
      ts.tv_sec = msec / 1000;
      ts.tv_nsec = (msec % 1000) * 1000000;
      res = nanosleep(&ts, &ts);

      return res;
}


void* threadfunc(void* thread_param)
{

    // TODO: wait, obtain mutex, wait, release mutex as described by thread_data structure
    // hint: use a cast like the one below to obtain thread arguments from your parameter
    // struct thread_data* thread_func_args = (struct thread_data *) thread_param;
    
    struct thread_data *thread_func_args = (struct thread_data *)thread_param;


    msleep(thread_func_args->obtain_ms);     // First sleep

    
    int rc_1 = pthread_mutex_lock(thread_func_args->thread_mutex);     // Acquire lock 
    if (rc_1 != 0) {
      printf("Mutex lock failed with error: %d\n", rc_1);
    }
    else {
      msleep(thread_func_args->release_ms);      // Second sleep

      int rc_2 = pthread_mutex_unlock(thread_func_args->thread_mutex);   // Release lock
      if (rc_2 != 0) {
        printf("Mutex unlock failed with error: %d\n", rc_2);
      }
      else {
        printf("Mutex functionality successful.\n");
        thread_func_args->thread_complete_success = true;
      }
    }

    return thread_param;
}


bool start_thread_obtaining_mutex(pthread_t *thread, pthread_mutex_t *mutex,int wait_to_obtain_ms, int wait_to_release_ms)
{
    /**
     * TODO: allocate memory for thread_data, setup mutex and wait arguments, pass thread_data to created thread
     * using threadfunc() as entry point.
     *
     * return true if successful.
     *
     * See implementation details in threading.h file comment block
     */
    struct thread_data *data = malloc(sizeof(struct thread_data));
    if (data == NULL) {
      printf("Data memory allocation failed.\n");
      return false;
    }

    data->obtain_ms = wait_to_obtain_ms;
    data->release_ms = wait_to_release_ms;
    data->thread_mutex = mutex;
    data->thread_complete_success = false;



    int rc = pthread_create(thread, 
        NULL, 
        threadfunc,
        data); 


    if (rc != 0) {
      free(data);
      return false;
    }
    else {
      return true;
    }
}

