#include <syslog.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>




int main(int argc, char *argv[]) {


  openlog(NULL, 0, LOG_USER);
  
  if (argc != 3) {
    syslog(LOG_ERR, "Incorrect number of arguments. Expected 2, received %d\n", argc - 1);
    return 1;
  }

  const char *writefile = argv[1];
  const char *writestr = argv[2];

  int filedesc = open(writefile, O_TRUNC|O_CREAT|O_WRONLY, 0644);
  if (filedesc < 0){
    syslog(LOG_ERR, "Failed to open specified filepath: %s\n", strerror(errno));
    return 1;
  }
  else {
    ssize_t write_result = write(filedesc, writestr, strlen(writestr));
    if (write_result == -1){
      syslog(LOG_ERR, "Failed to write to file: %s\n", strerror(errno));
      return 1;
    }
    else if (strlen(writestr) != write_result) {
      syslog(LOG_ERR, "Failed to write the correct string length. Expected %ld, wrote %ld\n", strlen(writestr), write_result);
      return 1;
    }
    else{
      syslog(LOG_DEBUG, "Writing %s to %s\n", writestr, writefile);
    }
  }

  int close_result = close(filedesc);
  if (close_result == -1) {
    syslog(LOG_ERR, "Failed to close file: %s\n", strerror(errno));
    return 1;
  }

  syslog(LOG_DEBUG, "File written successfully."); 
  return 0; 

}
