#!/bin/bash
file="tmp2.log"
while true
do


	data=`./slot >> $file`
	echo -e "\n \n" >>$file
	sleep 0.1

done
