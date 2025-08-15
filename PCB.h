#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include "rscTbl.h"
#include "tables.h"
#ifndef second
#define second 1000000000
#define HALFSECOND 500000000
#endif
#ifndef PCBSTRUCT
#define PCBSTRUCT
#define PCBMAX 20
#define SYSMAX 18
struct PCB {
	int num;		//number this entered the system as
	int occupied;	//either true or false
	pid_t pid;		//process id of this child
	int blocked;		//flag as to whether ps is blocked or not
	int rs[10];		//indicates count of rsc type n
	int rq[10];

};
int msgTrack(PCB* pcb, int msgtr, int* oint){
	int testPid;	//holds a pid to check if we've looped the entire tbl
	int i = 0;
	//do-while loop to check for processed blocked
	do{
		//loop to next pid
		while(pcb[msgtr].pid == 0){
			msgtr++;
			if(msgtr > 19){
				msgtr = 0;
			}
		}
		//grab the first valid pid we can grab
		if(i == 0){
			testPid = pcb[msgtr].pid;
		}
		//only checks after a testpid has been selected
		else{
			if(testPid == pcb[msgtr].pid){
				return msgtr;
				//return -1
			}
		}
		i++;
	}while(pcb[msgtr].blocked == 1);
	return msgtr;
}
//outputs the PCB table
void PCBOut(FILE* logfile, PCB* psTable){
	int totalRows = PCBMAX;
	fprintf(stdout, "|%-6s|%-10s|%-3s|%-3s|%-3s|%-3s|%-3s|%-3s|%-3s|%-3s|%-3s|%-3s|\n",
			 "Entry", "PID", "rs0", "rs1", "rs2", "rs3", "rs4", "rs5", "rs6", "rs7", "rs8", "rs9");
	fprintf(logfile, "|%-6s|%-10s|%-3s|%-3s|%-3s|%-3s|%-3s|%-3s|%-3s|%-3s|%-3s|%-3s|\n",
			 "Entry", "PID", "rs0", "rs1", "rs2", "rs3", "rs4", "rs5", "rs6", "rs7", "rs8", "rs9");
	for(int i = 0; i < totalRows; i++){
		fprintf(stdout, "|%-6d|%-10d|%-3d|%-3d|%-3d|%-3d|%-3d|%-3d|%-3d|%-3d|%-3d|%-3d|\n", 
				i, psTable[i].pid, psTable[i].rs[0], psTable[i].rs[1], psTable[i].rs[2], psTable[i].rs[3], psTable[i].rs[4], psTable[i].rs[5], psTable[i].rs[6], psTable[i].rs[7], psTable[i].rs[8], psTable[i].rs[9]);
		fprintf(logfile, "|%-6d|%-10d|%-3d|%-3d|%-3d|%-3d|%-3d|%-3d|%-3d|%-3d|%-3d|%-3d|\n", 
				i, psTable[i].pid, psTable[i].rs[0], psTable[i].rs[1], psTable[i].rs[2], psTable[i].rs[3], psTable[i].rs[4], psTable[i].rs[5], psTable[i].rs[6], psTable[i].rs[7], psTable[i].rs[8], psTable[i].rs[9]);
	}
}
//Edits the PCB entry for each process (in and out)
void PCBCreate(PCB *entry, pid_t pid, int sec, int nano, int num){
	entry->occupied = 1;
	entry->pid = pid;
	for(int i = 0; i<10; i++){
		entry->rq[i] = 0;
	}
	for(int i = 0; i<10; i++){
		entry->rs[i] = 0;
	}
}
//PCBBlock sets values for a to-be waiting blocked program
void PCBBlock(PCB *entry){
	entry->blocked = 1-entry->blocked;
}
//updayes rsc counts on the table
void PCBUpdate(PCB *entry, int res, int direction){
	if(direction > 0){
		entry->rs[res]++;
		//could be edited to support >1
		if(entry->rq[res] == 1){
			entry->rq[res]-=1;
		}
	}
	if(direction < 0){
		entry->rs[res]--;
	}
}
//deletes a PCB table entry
void PCBDelete(PCB *entry){
	entry->occupied = 0;
	entry->pid = 0;
	entry->blocked = 0;
	for(int i = 0; i<10; i++){
		entry->rq[i] = 0;
	}
}
//checks for empty rows in the PCB table
int PCBCheck(PCB* processTable){	
	for(int i = 0; i < PCBMAX; i++){
		if(processTable[i].occupied){
			return 0;
		}
	}
	return 1;
}
//sets which resource we want
void PCBRequest(PCB* entry, int rsc){
	entry->rq[rsc] += 1;
}
//checks if we can unblock a process
void unblockChk(PCB* pcb, rsc* rscT){
	//for each ps in the pcb
	for(int j = 0; j<PCBMAX;j++){
		//if the ps is blocked
		if(pcb[j].blocked == 1){
			int unblocked = 0;
			//check if it's blocked
			for(int i = 0;i<RSCTYPES ;i++){
			//if the table has the resources, unblock
				if(pcb[j].rq[i] >0 && rscT[i].instance > 0){
					PCBBlock(&pcb[j]);
					stats[1]++;
					PCBUpdate(&pcb[j],i, 1);
					rscAllocate(rscT,i);
				}
				if(pcb[j].rq[i] ==0){unblocked++;}
			}
			//unblock the process if we are still here in error
			if(unblocked == RSCTYPES){
				PCBBlock(&pcb[j]);
			}
		}
	}
}
#endif
