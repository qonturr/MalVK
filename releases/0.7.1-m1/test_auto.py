import subprocess,tempfile
from pathlib import Path
src=Path(__file__).with_name('profile.inc').read_text()+r"""
#include <assert.h>
int main(void){
 assert(!strcmp(mv_detect_policy("wine",0).game,"brick-rigs"));
 assert(!strcmp(mv_detect_policy("isaac-ng.exe",0).game,"isaac"));
#define G (1ull << 30)
 assert(mv_pick_policy(NULL,0).reserve==0);
 assert(mv_pick_policy("",4*G).reserve==384);
 assert(mv_pick_policy("wine",6*G).reserve==384);
 assert(mv_pick_policy("wine",6*G+1).reserve==256);
 assert(mv_pick_policy("wine",8*G).reserve==256);
 assert(mv_pick_policy("wine",12*G).reserve==0);
 assert(mv_pick_policy("C:\\games\\ISAAC-NG.EXE",12*G).reserve==512);
 assert(mv_pick_policy("isaac-ng.exe.bak",8*G).reserve==256);
 assert(mv_pick_policy("/isaac-ng.exe/other.exe",8*G).reserve==256);
 assert(mv_pick_policy("The Binding of Isaac: Repentance+",4*G).reserve==512);
 assert(!strcmp(mv_pick_policy("/steam/DeadCells.exe",8*G).game,"dead-cells"));
 assert(!strcmp(mv_pick_policy("PUKEY_GODDESS_SHOT_TRICK-Win64-Shipping.exe",8*G).game,"pukey"));
 assert(!strcmp(mv_pick_policy("Cult of the Lamb.exe",8*G).game,"cult"));
 assert(!strcmp(mv_pick_policy("Sipho.exe",8*G).game,"sipho"));
 assert(!strcmp(mv_pick_policy("NecroDancer.exe",8*G).game,"necro"));
 assert(!strcmp(mv_pick_policy("BrickRigs-Win64-Shipping.exe",8*G).game,"brick-rigs"));
}
"""
with tempfile.TemporaryDirectory() as d:
 subprocess.run(['cc','-Wall','-Werror','-x','c','-','-o',d+'/test'],input=src,text=True,check=True)
 subprocess.run([d+'/test','C:/BrickRigsSteam-Win64-Shipping.exe'],check=True)
print('PASS 18 policy cases')
