#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/msg.h>
#include <errno.h>
#include <cstdlib>
#include <cstdio>
#include <unistd.h>
#include "msgbuffer.h"
#define SHMKEY 779988 //common key
#define RSCKEY 997788 //common key
#define BUFFSZ (sizeof(int) * 2)
#ifndef SECOND
#define second 1000000000
#endif
#define QUANTUM 2500
#define REQUESTED 70
#define RELEASED 100
#define TERMED 0
#define REQUEST 1
#define RELEASE -1
#define TERM 0
int judgeProb(int prob, int time){
	if(prob == TERMED && time >= 1){
		return TERM;
	}
	//checks # of supposedly alloc'd 
	if(prob < REQUESTED){
		return REQUEST;
	}
	return RELEASE;
}
int main(int argc, char** argv) {
	//setup for time to live and pids
	//int timeQuantum = std::stoi(argv[1]);
	pid_t user, oss;
	oss = getppid();
	user = getpid();
	//msgqueue setup
	msgbuffer buf;
	buf.mtype = 1;
	int requestData,reqrsc, msqid;	  //trackers for what is being done
	requestData = reqrsc = msqid = -2;//and which resource is requested
					  //plus msg queue ID. 
	key_t key;
	//get a key for the msg queue
	if ((key = ftok("msgq.txt", 1)) == -1){
		perror("ERROR:user.cpp:main:\n ftok error\n");
		exit(1);
	}
	//message queue setup
	if ((msqid = msgget(key, PERMS)) == -1){
		perror("ERROR:user.cpp:main:\n msgget error\n");
		exit(1);
	}
	//get shared memory block
	int shmid = shmget(SHMKEY, BUFFSZ, 0777);
	if(shmid == -1){
		fprintf(stderr, "ERROR: user.cpp: main:\n"
				" Error in shmget.\n");
	}
	//attach to shared memory
	int * wint = (int*)(shmat(shmid, 0, 0));
	if(wint <= 0){
		fprintf(stderr, "ERROR: user.cpp: main:\n"
				" Error, shm attach failed");
	}
	//take actions
	fprintf(stdout, "User PID:%d PPID:%d SysClockS: %d SysClockNano: "
			"%d--Just starting\n", user, oss, wint[0], wint[1]);
	int i = 1;
	bool done = false;
	int TTR = -1;  //Time to run (this time)
	//while the clock is still going, gain permission to check, then
	srand(user);

	while(!done){
		//msgQ usage
		if(msgrcv(msqid, &buf, sizeof(msgbuffer), getpid(), 0) == -1){
			perror("ERROR:user.cpp:main:\n "
					"failed to receive msg from oss.");
			exit(TTR);
		}
		//set time to be utilized
		//checks to see whether we are continuing, 
		buf.rscData = (rand()%10)+1;//selects which rsc we want 
					//to do something (if any) with
		reqrsc = buf.rscData-1;	//holds position in rs array
		requestData =		//request data on whether we terminate	
			judgeProb(rand()%100,wint[0]);//release, or request
		if(requestData == 0){
			buf.rscData = 0;
		}
	//buf.requestData = status;//selects what to do with or w/o a rsc
		buf.rscData = buf.rscData * requestData;
		buf.mtype = oss;
		if(msgsnd(msqid,&buf,sizeof(msgbuffer)-sizeof(long), 0) 
				== -1){
			perror("ERROR:user.cpp:main:\n "
				"failed to send msg to oss.");
			exit(1);
		}
		if(requestData == TERM){
			fprintf(stdout, 
			"User PID:%d PPID:%d SysClockS: %d SysClockNano: "
			"%d--Terminating\n", user, oss, wint[0], wint[1]);
			exit(0);
		}
		i++;
	}
	exit(1);
}
