#include "PCB.h"
#include "rscTbl.h"
#ifndef DEADLOCK
#define DEADLOCK
void solveDeadlock(FILE* log, PCB* pcb, int* finish, rsc* avail, int* launched);
bool requestAvailable(PCB *reqalloc, const int *avail, const int pnum);

bool deadlock(FILE* log, rsc *available, PCB *reqalloc, int* launched, bool dp){
	//dp is for "depth" as in, are we in the recursion after a deadlock
	//so as not to spam incorrect information
	int work[RSCTYPES];		//m resources
	int finish[PCBMAX];		//n processes
	bool mode = false;
	//set work array to available remaining instances and
	//set processes as "incomplete"
	for(int i = 0; i<RSCTYPES; i++){
		work[i] = available[i].instance;
	}
	for(int i = 0; i<PCBMAX; finish[i++] = false);
	//cycle through the process list and try to solve them one at a time
	int p;
	for(p = 0; p<PCBMAX; p++){
		if(finish[p]){continue;}//end loop here if true already
		//check if everything requested is available
		if(requestAvailable(reqalloc,work,p)){
			finish[p] = true;\
			for(int i = 0; i < RSCTYPES; i++){
				work[i] += reqalloc[p].rs[i];
			}
			p = -1;
		}
	}
	//if we're not fixed by now, we're deadlocked
	int lastLocked = -1;
	//check who is last locked
	for(p = 0; p < PCBMAX; p++){
		if(reqalloc[p].occupied){
			stats[9]++;	
		}
		if(!finish[p]){
			lastLocked = p;
		}
	}
	//log all information and attempt to solve the deadlock if we are
	//in fact deadlocked
	if(lastLocked != -1){
		outLogDdlckS(log, false);
		for(p = 0; p < PCBMAX; p++){
			if(!finish[p]){
				outLogDdlck(log, p, (p == lastLocked) );
			}
		}
		outLogDdlckS(log, true);
		mode = true;
		outLogABgn(log);
		solveDeadlock(log, reqalloc, finish, available, launched);
	}
	if(!dp){
		stats[7]++;
		outLogRslv(log, mode);
		stats[6]=((stats[8]/stats[9])+(stats[5]*(stats[7]-1)))/stats[7];
		stats[5] = (stats[8] + (stats[5] * (stats[7]-1)))/stats[7];
		stats[9] = 0;
		stats[8] = 0;
	}
	//tell main we were deadlocked
	return(lastLocked != -1);
}
//cycles through the resources, seeing which ones have available requests to 
//answer blocked programs at the current juncture
bool requestAvailable(PCB *reqalloc, const int *avail, const int pnum){
	int i;
	for(i = 0;i<RSCTYPES; i++){
		//if the request wants more than is available
		if(reqalloc[pnum].rq[i] > avail[i]){
			break;
		}
	}
	//returns if we got through the table 
	//and thus can solve outstanding requests
	return(i==RSCTYPES);
}
//attempts to solve an existing deadlock
void solveDeadlock(FILE* log, PCB* pcb, int* finish, rsc* avail, int* launched){
	//variables to count up resources, and kill that specific process
	//not the most ideal, as the selection could be made by "which rs are"
	//"deadlocked", and who has the most of thosebut it's serviceable
	int totalHeld;
	int highestTotal = 0;
	int killme = -1;
	for(int i = 0; i<PCBMAX; i++){
		//ensures we don't kill an unblocked process
		if(finish[i]){continue;}
		totalHeld = 0;
		//add up
		for(int j = 0; j < RSCTYPES; j++){
			totalHeld += pcb[i].rs[j];
		}
		//compare
		if(totalHeld > highestTotal){
			highestTotal = totalHeld;
			killme = i;
		}
	}
	//kill the hungriest one
	stats[2]++;
	stats[8]++;
	outLogKill(log, killme, pcb[killme].pid);
	kill(pcb[killme].pid, SIGKILL);
	outLogDdlckKS(log);
	//restore resources to the rsc table
	for(int j = 0; j <RSCTYPES; j++){
		outLogDdlckK(log, j, processTable[killme].rs[j],
				(j == RSCTYPES -1));
		while(processTable[killme].rs[j] > 0){
			processTable[killme].rs[j]--;
			rscTable[j].instance++;
		}
	}
	PCBDelete(&pcb[killme]);
	*launched = *launched - 1;
	//recurs until the deadlock is resolved
	deadlock(log,avail,pcb,launched,true);
}
#endif
