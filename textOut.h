#include <stdio.h>
#include "PCB.h"
#include "tables.h"
#ifndef TEXTOUTOSS
#define TEXTOUTOSS
//help, could probably be in an "oss_utils" header file along with the PCB related files
void help(){
	printf("Purpose is to fork several executables [user_proc] off of\n"
			"initial executable [oss]. This is to be done on a\n"
			"timer, synched between OSS, which increments the\n"
			"timer, and the workers, who read the timer via a\n"
			"message passing system. The two synchronize a\n"
			"resource table which is simulated as a set of shared\n"
		        "resources between all programs, if a resource is\n"
			"unavailable, it is skipped. If, at deadlock check\n"
			"time, it is proven that a/multiple programs can't\n"
			"resolve, oss will kill users until all other users\n"
			"can resolve."
		"-h: Help command, view the help instructions,\n"
		"    Which is what you are viewing right now.\n"
		"-n: This number will indicate how many child\n"
		"    programs will be launched in total.\n"
		"-s: This number will indicate how many child\n"
		"    programs will be active simultaneously.\n"
		"-i: Interval in milliseconds between forking new\n"
	        "    worker processes.\n"
		"-v: Sets the program to run in verbose mode, which\n"
		"    outputs more information to the output logfile.\n"
		"-f: File name for the oss processes' log output\n"
	"Defaults for each argument: -n:5, -s:4, -i:1, -f:logfile.txt\n");
}
//outputs when user requests a resource
void outLogRcv(FILE* log, int msgTracker, int pid, int rs, int sec, int nano){
	fprintf(log, "USER_PROC: user P%d, PID %d, requesting R%d "
			"at time %d:%d\n", msgTracker, pid, rs, sec, nano);
}
//outputs when a rs is granted (only in verbose mode)
void outLogGnt(FILE* log, int msgTracker, int pid, int rs, int sec, int nano){
	if(verbose){
		fprintf(log, "OSS: Granting user P%d, PID %d, request R%d "
			"at time %d:%d\n", msgTracker, pid, rs, sec, nano);
	}
}
//outputs when a user releases a rs and (verbose only) when the OSS receives it
void outLogRls(FILE* log, int msgTracker, int pid, int rs, int sec, int nano){
	fprintf(log, "USER_PROC: user P%d, PID %d, releasing R%d "
			"at time %d:%d\n", msgTracker, pid, rs, sec, nano);
	if(verbose){
		fprintf(log, "OSS: From user P%d, PID %d, "
				"receiving released R%d "
			"at time %d:%d\n", msgTracker, pid, rs, sec, nano);
	}
}
//outputs when a user is messaged
void outLogSnd(FILE* log, int msgTracker, int pid, int sec, int nano){
	fprintf(log, "OSS: messaging user P%d, "
		"PID %d, at time %d:%d\n", msgTracker, pid, sec, nano);
}
//outputs (verbose only) when a user is refused resources
void outLogBlk(FILE* log, int msgTracker, int rs, int pid, int sec, int nano){
	if(verbose){
		fprintf(log, "OSS: Refusing user P%d, too few of R%d, blocking "
		"PID %d, at time %d:%d\n", msgTracker, rs, pid, sec, nano);
	}
}
//outputs current system resources
void outLogRs(FILE* log, rsc* rs){
	fprintf(log, "CURRENT SYSTEM RESOURCES: R0:%-2d, R1:%-2d, R2:%-2d, "
			"R3:%-2d, R4:%-2d, R5:%-2d, R6:%-2d, R7:%-2d, R8:%-2d, "
			"R9:%-2d\n", rs[0].instance, rs[1].instance, 
			rs[2].instance, rs[3].instance, rs[4].instance, 
			rs[5].instance, rs[6].instance, rs[7].instance, 
			rs[8].instance, rs[9].instance);
}
//outputs when deadlock detection starts
void outLogDtct(FILE* log, int sec, int nano){
	fprintf(log, "OSS: Running deadlock detection at time %d:%d\n", 
		sec, nano);	
}
//outputs when the deadlock detection is run
void outLogRslv(FILE* log, bool mode){
	if(!mode){
		fprintf(log, "OSS: System is not in deadlock.\n");
		return;
	}
	fprintf(log, "     System is no longer in deadlock.\n");
}
//outputs when a deadlock occurs and an attempt to resolve starts
void outLogABgn(FILE* log){
	fprintf(log, "     Attempting to resolve deadlock...\n");
}
//outputs when the deadlock handler kills a ps
void outLogKill(FILE* log, int psid, int pid){
	fprintf(log,"     Killing process P%d. PID %d:\n", psid, pid);
}
//outputs rs one at a time when a ps is killed
void outLogDdlckK(FILE* log, int rs, int amt, bool done){
	char* punc = (char*)malloc(sizeof(char)*2);
        *punc = ',';
	if(done){*punc = '\n';}
	fprintf(log, " R%d:%d%c", rs, amt, *punc);
}
//outpus each ps that is deadlocked
void outLogDdlck(FILE* log, int ps, bool done){
	char* punc = (char*)malloc(sizeof(char)*2);
        *punc = ',';
	if(done){*punc = ' ';}
	fprintf(log, " P%d%c", ps, *punc);
}
//starts output for which resources are released
void outLogDdlckKS(FILE* log){
	fprintf(log,"          Resources released are as follows:\n         ");
}
//outputs start and end of line regarding processes that are deadlocked
void outLogDdlckS(FILE* log, bool end){
	if(end){
		fprintf(log, "deadlocked.\n");
		return;
	}
	fprintf(log, "     Processes");
}
//outputs when a user terminates at its own request
void outLogTerm(FILE* log, int psid, int pid, int sec, int nano){
	fprintf(log, "OSS: terminating user P%d, "
		"PID %d, at time %d:%d\n", psid, pid, sec, nano);
}
//same, but without pid
void outLogTerm(FILE* log, int pid, int sec, int nano){
	fprintf(log, "OSS: terminating user "
		"PID %d, at time %d:%d\n", pid, sec, nano);
}
void outStats(FILE* log){
	fprintf(log, "\n\n%f requests were granted immediately.\n"
			"%f requests were granted after being blocked.\n"
			"%f programs were terminated by deadlock solution.\n"
			"%f programs were terminated by successful "
			"resolution.\n"
			"Deadlock detection ran %f times\n"
			"Deadlock detection ran deadlock resolution %f times.\n"
			"Deadlock detection terminated an average of %f "
			"processes.\n"
			"Deadlock detection terminated an average %f percent"
			" of processes.\n", stats[0], stats[1], stats[2],
			stats[3], stats[4], stats[7], stats[5], (stats[6]*100));
	fprintf(stdout, "\n\n%f requests were granted immediately.\n"
			"%f requests were granted after being blocked.\n"
			"%f programs were terminated by deadlock solution.\n"
			"%f programs were terminated by successful "
			"resolution.\n"
			"Deadlock detection ran %f times\n"
			"Deadlock detection ran deadlock resolution %f times.\n"
			"Deadlock detection terminated an average of %f "
			"processes.\n"
			"Deadlock detection terminated an average %f percent"
			" of processes.\n", stats[0], stats[1], stats[2],
			stats[3], stats[4], stats[7], stats[5], (stats[6]*100));
}
#endif
