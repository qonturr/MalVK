"""Exercise the actual patched Mesa branches with a counting XCB stub."""
import subprocess,sys,tempfile
from pathlib import Path
src=Path(sys.argv[1] if len(sys.argv)>1 else '/opt/mvk/work/mesa/src/vulkan/wsi/wsi_common_x11.c').read_text()
a=src.index('   wsi_conn->has_present = pres_reply')
b=src.index('   wsi_conn->has_xfixes = xfixes_reply',a)
c=src.index('   uint32_t present_caps = 0;')
d=src.index('#endif',c)+len('#endif')
assert src.count('xcb_present_query_capabilities(conn, window)')==1
assert 'xcb_present_pixmap(' in src and 'xcb_present_select_input_checked(' in src
code=r"""
#include <stdint.h>
#include <stdbool.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#define HAVE_X11_DRM
#define mesa_logi(...) ((void)0)
typedef int xcb_present_query_version_cookie_t;
typedef int xcb_present_query_capabilities_cookie_t;
typedef struct {uint32_t major_version,minor_version;} xcb_present_query_version_reply_t;
typedef struct {uint32_t capabilities;} xcb_present_query_capabilities_reply_t;
static int query,major,minor,vcalls,return_caps;
static int xcb_present_query_version(int conn,int ma,int mi){vcalls++;return 1;}
static xcb_present_query_version_reply_t *xcb_present_query_version_reply(int conn,int cookie,void *err){
 if(major<0)return NULL;
 xcb_present_query_version_reply_t *p=calloc(1,sizeof *p);p->major_version=major;p->minor_version=minor;return p;}
static int xcb_present_query_capabilities(int conn,int window){query++;return 2;}
static xcb_present_query_capabilities_reply_t *xcb_present_query_capabilities_reply(int conn,int cookie,void *err){
 if(!return_caps)return NULL;
 xcb_present_query_capabilities_reply_t *p=calloc(1,sizeof *p);p->capabilities=42;return p;}
struct connection {bool has_present,malvk_query_caps;};
static void test(int enabled,int ma,int mi,int caps,int expect,int mods,int sync){
 struct connection obj={true,true},*wsi_conn=&obj;
 struct {int present;} ext={enabled},*pres_reply=&ext;
 int conn=1,window=2;
 bool has_present_v1_2=false,has_present_v1_4=false;
 query=vcalls=0;major=ma;minor=mi;return_caps=caps;
"""+src[a:b]+src[c:d]+r"""
 assert(vcalls==enabled && query==expect);
 assert(has_present_v1_2==mods && has_present_v1_4==sync);
 assert(present_caps==(expect&&caps?42:0));}
int main(void){
 test(0,1,4,1,0,0,0);
 test(1,-1,0,1,0,0,0);
 test(1,1,0,1,0,0,0);
 test(1,1,1,1,1,0,0);
 test(1,1,2,1,1,1,0);
 test(1,1,4,1,1,1,1);
 test(1,1,4,0,1,1,1);
 test(1,2,0,1,1,1,1);
 puts("PASS 8 Present negotiation cases");}
"""
with tempfile.TemporaryDirectory() as work:
 exe=work+'/present'
 subprocess.run(['cc','-Wall','-Werror','-x','c','-','-o',exe],input=code,text=True,check=True)
 subprocess.run([exe],check=True)
