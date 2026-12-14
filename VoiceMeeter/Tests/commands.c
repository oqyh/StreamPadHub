#include "../src/vm_commands.h"
#include <assert.h>
#include <stdio.h>

static float strip3,strip4;
static int mixer(const char *name,float *out){
    if(!strcmp(name,"Strip[3].A2"))*out=strip3;
    else if(!strcmp(name,"Strip[4].A2"))*out=strip4;
    else return 0;
    return 1;
}
int main(void){
    assert(vmEvaluate(VM_ON_EXAMPLE,mixer)==0);
    strip3=1;assert(vmEvaluate(VM_ON_EXAMPLE,mixer)==0);
    strip4=1;assert(vmEvaluate(VM_ON_EXAMPLE,mixer)==1);
    strip3=0;assert(vmEvaluate("Strip[3].A2=1;Strip[9].A2=1",mixer)==-1);
    assert(vmEvaluate("Bus[0].gain = -2.25; ",NULL)==1);
    assert(vmEvaluate("Strip[3].A2 = 1; broken",NULL)==-1);
    assert(vmEvaluate("Strip[3].A2=nan",NULL)==-1);
    assert(vmEvaluate("Strip[3].A2=1e9999",NULL)==-1);
    assert(vmEvaluate(VM_OFF_EXAMPLE,NULL)==1);
    assert(vmEvaluate("",NULL)==-1);
    assert(vmEvaluate("Strip[4].Mute = 1; Bus[0].Gain = -3.5",NULL)==1);
    assert(vmEvaluate("Strip[4].Mute = 1; Bus[0].Gain = -3.5",mixer)==-1);
    assert(vmEvaluate("Strip[4].Mute = 1; Run()",NULL)==-1);
    puts("VoiceMeeter command parsing, invalid input and mixed state checks passed.");
    return 0;
}
