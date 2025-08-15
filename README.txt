///////////////////////////////////////////////////////////////////////////////
//Programmer:		Gregory Shelton
//Class:		CS 4760
//Instructor:		Mark Hauschild
//Date Started:		10/30/2024
//Date Readme 1st cmplt:11/16/2024
//Notes:		5th project, resource management, deadlock resolution.
//Invocation:		./oss [hvn:s:t:i:]
//			./oss -n 7 -s 2 -i 10 -f logfile
//			would activate 7 workers, allowing 2 to run at a time,
//			with one being launched every 10 milliseconds
//			outputting oss's output to a file named "logfile"
//			(Note that all arguments must be numbers, 
//			h is optional for help manual, v is for verbose mode
//			(more logfile data) otherwise, 
//			-f is the only exception to this rule)
///////////////////////////////////////////////////////////////////////////////
Purpose is to fork several executables [user_proc] off initial executable [oss].
This is to be done on a timer, synched between OSS, which increments the timer,
and the workers, who read the timer via a message passing system. The two sync-
ronize a resource table which is simulated as a set of shared resources between
all programs, if a resource is unavailable, it is skipped. If, at deadlock check
time, it is proven that a/multiple programs can't resolve, oss will kill the 
users until all other users can resolve.
		-h: Calls help manual
		-n: Sets number of processes to fork off
		-s: Sets number of processes to allow to run at a time
		-i: Interval in milliseconds between forking new worker 
		    processes
		-f: Name of log file 
		Defaults: -n:7, -s:4, -t:1000, -f:logfile.txt.
///////////////////////////////////////////////////////////////////////////////
Actions taken:
		Happier with the amount of code in OSS, could still pull some of
		the logs out, but not knowing which logs will stay, this is fine
		for now. PCBStruct.h is not included in make as nothing needs to
		touch it. Have issues *stopping* output. It either immediately
		ceases logfile output or ignores the protections I have.
		Went with a simple "kill whoever has the most resources out of
		whomever's decided to deadlock" system. Not efficient in 
		practice, should really be killing whomever has the most of the
		requested resources/whatever resource is deadlocked, but this
		should do for now. 
