#!/bin/sh

writefile=$1          # full path to file
writestr=$2           # text string to write to file
  
if [ $# -ne 2 ]
then
    echo "Incorrect number of arguments. Received $# but was expecting 2."
    exit 1
fi

if ! mkdir -p "$(dirname "${writefile}")"
then
  echo "Failed - could not create directory."
  exit 1
fi


if ! echo "${writestr}" > "${writefile}"     # Write content to file
then 
  echo "Write operation failed."
  exit 1
else 
  echo "Success."
  exit 0
fi
