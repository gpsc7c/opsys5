#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
#include <iostream>
#include <string>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/msg.h>
#include <errno.h>
#include <time.h>
#define SHMKEY 779988 //common key
#define RSCKEY 997788 //common key
#define BUFFSZ (sizeof(int) * 2)
#include "tables.h"
#include "textOut.h"
#include "handlers.h"
#include "increment.h"
#include "msgbuffer.h"
#include "deadlock.h"

int main(int argc, char** argv){
	std::string* args;
	args = argHandler(argc, argv);
	if(args == NULL){
		return 0;
	}
	//convert args data to usable ints before it is used in forks and user
	int childNum = std::stoi(args[0]);	//total number of children
	int childMax = std::stoi(args[1]);	//child maximum at a time
	if(childMax > SYSMAX && childNum > SYSMAX){
		fprintf(stderr, "ERROR:oss.cpp:main:\n"
				"Attempting to run too many processes\n"
				"The table holds a maximum of %d, and"
				" needs space to manouevre them.\n", PCBMAX);
		exit(1);
	}
	//child spawning interval
	int intervalN = (std::stoi(args[2])*1000000);
	for(int i = 0; i < STATISTICS; i++){
		stats[i] = 0;
	}
	std::string logName = args[3];//name of logfile
	int unlaunched = childNum;  //counter for processes yet to be launched
	int currentLaunched = 0;   //tracks current active programs
	int stat, prevSec, prevNano;//tracking variables for previous 
				    //information and status
	//declarations for variables used in loops
	FILE *logfile = fopen(logName.c_str(), "wa");
	if(logfile == NULL){
		perror("ERROR:oss.cpp:main\n Error opening file");
		return 1;
	}
	rsTblGen(rscTable);
	///////////////msg buffer setup//////////////
	msgbuffer buf1;
	int msqid;
	key_t key;
	system("touch msgq.txt");

	//get a key for the msg queue
	if ((key = ftok("msgq.txt", 1)) == -1){
		perror("ERROR:oss.cpp:main:\n ftok\n");
		fclose(logfile);
		exit(1);
	}
	//message queue setup
	if ((msqid = msgget(key, PERMS | IPC_CREAT)) == -1){
		perror("ERROR:oss.cpp:main:\n msgget error\n");
		fclose(logfile);
		exit(1);
	}
	//declaration of variables necessary for the working part of the
	//process and executing the workers.
	pid_t childPid, termPid;
	childPid = termPid = 1;
	char progName[] = "./user_proc";
	//gets the shared memory block
	int shmid = shmget(SHMKEY, BUFFSZ, 0777 | IPC_CREAT);
	//int rscid = shmget(RSCKEY, RSCTBLSZ, 0777 | IPC_CREAT);
	if(shmid == -1 /*|| rscid == -1*/){
		fprintf(stderr, "ERROR: oss.cpp: main:\n"
				" Error in shmget.\n");
		fclose(logfile);
		return 1;
	}
	//attach the pointer to the shared block
	int * oint = (int*)(shmat(shmid, 0, 0));
	//rsc * rscTbl = (struct rsc*)(shmat(rscid, 0, 0));
	if(oint <= 0/*|| rscTbl <=0*/){
		perror("ERROR: oss.cpp: main:\n Error, shm attach failed:\n");
		fclose(logfile);
		shmctl(shmid, IPC_RMID, NULL);//free shared memory	
		return 1;
	}
	//seconds and nanoseconds
	oint[0] = oint[1] = prevSec = prevNano = 0;
	
	alarm(60);
	
	//set seed
	time_t seed;
	seed = time(NULL);
	srand(seed);
	int verboseTrack = 0;	//iterator to keep track of how many msgs sent
				//between outputs in verbose mode
	int msgTracker = 0;	//iterator for keeping track of who to send
				//msgs to
	PCBOut(logfile, processTable);
	rscOut(rscTable, logfile);
	do{	
		//checks for space in table and amount of time passed 
		//being sufficient
		int emptyTable = PCBCheck(processTable);
		int ivlGood = intervalCheck(oint[0], oint[1], 
				prevSec, prevNano, 0, intervalN);
		//check to see if we're below max concurrent workers, 
		//we still need to launch more and either the table 
		//is empty or enough time has passed
		if((currentLaunched < childMax && unlaunched > 0) 
				&& (ivlGood || emptyTable)){
			//ANY OSS NECESSARY RANDOM NUMS GO HERE FOR NOW
			//arguments for forked process
			char* uArgs[] = {progName}; 
			childPid = fork(); //Child splits from parent here
			//on success exec, on fail error
			if(childPid == 0){
				//being called w/ placeholder for now
				execl(uArgs[0],uArgs[0], NULL);
			}
			if(childPid == -1){
				fprintf(stderr, "ERROR: oss.cpp: main:\n"
						" Failed to fork.\n");
			}
			//entry into PCB behavior
			int i = 0;	
			//check until unoccupied
			while(processTable[i].occupied && i != PCBMAX){
				++i;
			}
			//outputs logs and creates a new PCB entry, 
			//then enqueues it
			PCBCreate(&processTable[i], childPid, oint[0], oint[1],
					childNum - (unlaunched -1));
			//set time for interval
			prevSec = oint[0];	
			prevNano = oint[1];
			//increments counters
			++currentLaunched;
			--unlaunched;			
		}
		bool isTerm = false;	
		//check if anyone is in the system
		if(currentLaunched != 0){
			//increment clock and cgeck for deadlock if necessary
			if(incrementClock(oint,processTable,rscTable,logfile)){
				outLogDtct(logfile, oint[0], oint[1]);
				stats[4]++;
				if(deadlock(logfile, rscTable,processTable, 
						&currentLaunched,false)){
					fprintf(stderr,"WE ARE DEADLOCKED\n");
					continue;
				}
			}
			//check too see if a ps can be unblocked and
			//who can have a msg sent to them
			unblockChk(processTable, rscTable);
			msgTracker = msgTrack(processTable, msgTracker, oint);
			if(processTable[msgTracker].blocked){
				msgTracker++;
				continue;
			}
			//send a message to whomever is in the system
			//to run for QUANTUM nanoseconds
			
			buf1.mtype = processTable[msgTracker].pid;
			//sends message
			outLogSnd(logfile, msgTracker, 
					processTable[msgTracker].pid, oint[0], 
					oint[1]);
			if (msgsnd(msqid, &buf1, 
				sizeof(msgbuffer)-sizeof(long), 0) == -1){
				printf("Error sending message to child %d\n",
						processTable[msgTracker].pid);
				exit(2);
			}
			//receive answer as what rs the child wants time usage
			if(msgrcv(msqid, &buf1, sizeof(msgbuffer), getpid(), 0)
					==-1){		
				perror("ERROR: oss.cpp: main:\n "
						"Error receiving msg\n");
				exit(1);
			}
	//limiting amt of data sent through msg q such that 1 var tells us
	//direction and which resource by the absolute value -1 calc below
			int rsc = abs(buf1.rscData) - 1;
			if(buf1.rscData == 0){
				isTerm = true;
				//release all resources tied to the ps
			}
			//case where an allocation request is made
			if(buf1.rscData > 0){
				outLogRcv(logfile, msgTracker, 
						processTable[msgTracker].pid, 
						rsc, oint[0], oint[1]);
				//case where a rs can be allocated
				if(rscTable[rsc].instance > 0){
					outLogGnt(logfile, msgTracker, 
						processTable[msgTracker].pid, 
						rsc, oint[0], oint[1]);
					//alloc a resource to the ps
					PCBUpdate(&processTable[msgTracker],
						rsc, buf1.rscData);
					rscAllocate(rscTable,rsc);
					verboseTrack = (verboseTrack+1)%21;
					stats[0]++;
				}
				//case wehere rs is not free to be allocated
				else{
					outLogBlk(logfile, msgTracker, rsc, 
						processTable[msgTracker].pid, 
						oint[0], oint[1]);
					PCBBlock(&processTable[msgTracker]);
					PCBRequest(&processTable[msgTracker], 
							rsc);
				}
			}
			//case where a var wants to be released and 
			//can be released.
			if(buf1.rscData < 0 && rscTable[rsc].instance < 20 
				 && processTable[msgTracker].rs[rsc] > 0){
				outLogRls(logfile, msgTracker, 
						processTable[msgTracker].pid, 
						rsc, oint[0], oint[1]);
			//release a resource from the ps
				PCBUpdate(&processTable[msgTracker],
					rsc, buf1.rscData);
				rscDeallocate(rscTable, rsc);
			}
			//check to see if we need to output the table
			//(every 20x on verbose)
			if(verbose && verboseTrack == 20){
				PCBOut(logfile, processTable);
				verboseTrack = 0;
			}
			//terminate child program
			if(isTerm){
				waitpid(-1, &stat, WNOHANG);
				//free all resources
				for(int j = 0; j <RSCTYPES; j++){
					while(processTable[msgTracker].rs[j]>0){
					       processTable[msgTracker].rs[j]--;
					       rscTable[j].instance++;
					}
				}
				outLogTerm(logfile, msgTracker, 
						processTable[msgTracker].pid, 
						oint[0], oint[1]);
				PCBDelete(&processTable[msgTracker]);
				currentLaunched--;
				stats[3]++;
			}
			//use the time sent by the message
			//update all parts of the PCB
			msgTracker++;
		}
	}while(unlaunched > 0 || currentLaunched != 0);
	//once all remaining children finish
	if(msgctl(msqid, IPC_RMID, NULL) == -1){
		perror("ERROR: oss.cpp: main:\n "
			"msgctl to get rid of queue in parent failed.\n");
		exit(2);
	}
	outStats(logfile);
	shmdt(oint);//detach from shared memory pointer
	shmctl(shmid, IPC_RMID, NULL);//free shared memory
	fclose(logfile);
	return 0;
}
