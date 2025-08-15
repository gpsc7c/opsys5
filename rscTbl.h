#include "rsc.h"
#ifndef RESOURCETABLE
#define RESOURCETABLE
//numbers of resource types and how many we start with
#define RSCTYPES 10
#define RSCINSTANCES 20
#define RSCTBLSZ (sizeof(struct rsc) * RSCTYPES * RSCINSTANCES)
//fills out the table
void rsTblGen(rsc* rscT){
	for(int i = 0; i < RSCTYPES; i++){
		rscT[i].type = i;
		rscT[i].instance = RSCINSTANCES;
	}
}
//allocates an instance to a process from the table
void rscAllocate(rsc* rs, int i){
	--rs[i].instance;
}
//allocates an instance from a process to the table
void rscDeallocate(rsc* rs, int i){
	++rs[i].instance;
}
//outputs the resource tabel
void rscOut(rsc* rs, FILE* log){
	fprintf(stdout, "|%-3s|%-3s|%-3s|%-3s|%-3s|%-3s|%-3s|%-3s|%-3s|%-3s|\n",
			"r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "r8", "r9");
	fprintf(stdout, "|%-3d|%-3d|%-3d|%-3d|%-3d|%-3d|%-3d|%-3d|%-3d|%-3d|\n",
			rs[0].instance, rs[1].instance, rs[2].instance, rs[3].instance, rs[4].instance, 
			rs[5].instance, rs[6].instance, rs[7].instance, rs[8].instance, rs[9].instance);

}
#endif
