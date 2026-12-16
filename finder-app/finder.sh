#!/bin/sh

if [ $# -ne 2 ]
then
  echo "Incorrect number of arguments. Expected 2."; exit 1
fi

filesdir=$1      # path to a directory to search in
searchstr=$2     # text string to be searched

if [ ! -d "${filesdir}" ]
then 
  echo "First argument is not a valid directory"; exit 1
fi


num_files=$(find "${filesdir}" -type f | wc -l)
matching_lines=$(grep -r "${searchstr}" ${filesdir} | wc -l)


echo "The number of files are ${num_files} and the number of matching lines are ${matching_lines}"
exit 0





