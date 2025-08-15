#ifndef TABLES
#define TABLES
#define STATISTICS 10
double stats[STATISTICS];
		//0 = how many requests granted immediately
		//1 = how many granted after waiting
		//2 = how many terminated by deadlock solution
		//3 = terminated successfully
		//4 = how many times deadlock detection ran
		//5 = avg pss it has to terminate each time
		//6 = percent removed each time
		//7 = times through deadlock killing procedure
		//8 = pss it killed this time
		//9 = pss in the table this time
#include "PCB.h"
#include "rscTbl.h"
//create table and ques, boolean for verbose mode
bool verbose = false;
struct PCB processTable[PCBMAX];
struct PCB readyQ[PCBMAX];
struct PCB blockQ[PCBMAX];
struct rsc rscTable[RSCTYPES];
#endif
