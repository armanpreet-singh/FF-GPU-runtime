#include "express-gpu/express_gpu_gl_tex_sub_image_2d_payload.h"
#include <stdio.h>
#include <string.h>
static int checks, failures;
static void check(int ok,const char *msg){++checks;if(!ok){++failures;fprintf(stderr,"FAIL: %s\n",msg);}}
static void write_header(unsigned char *p,uint32_t t,int32_t l,int32_t x,int32_t y,int32_t w,int32_t h,uint32_t f,uint32_t ty,int32_t n){
 size_t o=0;
#define PUT(v) do{memcpy(p+o,&(v),sizeof(v));o+=sizeof(v);}while(0)
 PUT(t);PUT(l);PUT(x);PUT(y);PUT(w);PUT(h);PUT(f);PUT(ty);PUT(n);
#undef PUT
}
#define RESET() do{ot=UINT32_MAX;ol=1;ox=2;oy=3;ow=4;oh=5;of=UINT32_MAX;oty=UINT32_MAX;on=6;}while(0)
#define CLEARED() (ot==0&&ol==0&&ox==0&&oy==0&&ow==0&&oh==0&&of==0&&oty==0&&on==0)
int main(void){
 const size_t n=EXPRESS_GPU_GL_TEX_SUB_IMAGE_2D_PAYLOAD_BYTES;
 unsigned char storage[EXPRESS_GPU_GL_TEX_SUB_IMAGE_2D_PAYLOAD_BYTES+8]; unsigned char *p=storage+1;
 uint32_t t=0x0DE1,f=0x80E1,ty=0x1401,ot=0,of=0,oty=0;
 int32_t l=-3,x=-4,y=5,w=1920,h=1080,buf=INT32_MAX,ol=0,ox=0,oy=0,ow=0,oh=0,on=0;
 memset(storage,0xA5,sizeof(storage));write_header(p,t,l,x,y,w,h,f,ty,buf);memset(p+n,0x5A,sizeof(storage)-n-1);
 check(n==36,"fixed header is 36 bytes");
 check(express_gpu_gl_tex_sub_image_2d_payload_layout(p,n,&ot,&ol,&ox,&oy,&ow,&oh,&of,&oty,&on),"unaligned exact-size decode");
 check(ot==t&&ol==l&&ox==x&&oy==y&&ow==w&&oh==h&&of==f&&oty==ty&&on==buf,"field order and values preserved");
 RESET();check(express_gpu_gl_tex_sub_image_2d_payload_layout(p,sizeof(storage)-1,&ot,&ol,&ox,&oy,&ow,&oh,&of,&oty,&on),"descriptor tail allowed");
 check(ot==t&&ol==l&&ox==x&&oy==y&&ow==w&&oh==h&&of==f&&oty==ty&&on==buf,"descriptor tail ignored");
 write_header(p,UINT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN,UINT32_C(0x80000001),UINT32_MAX,INT32_MIN);
 check(express_gpu_gl_tex_sub_image_2d_payload_layout(p,n,&ot,&ol,&ox,&oy,&ow,&oh,&of,&oty,&on),"signed boundaries decode");
 check(ot==UINT32_MAX&&ol==INT32_MIN&&ox==INT32_MAX&&oy==INT32_MIN&&ow==INT32_MAX&&oh==INT32_MIN&&of==UINT32_C(0x80000001)&&oty==UINT32_MAX&&on==INT32_MIN,"signed bounds and enum bits preserved");
 RESET();check(!express_gpu_gl_tex_sub_image_2d_payload_layout(p,n-1,&ot,&ol,&ox,&oy,&ow,&oh,&of,&oty,&on),"truncation rejected");check(CLEARED(),"outputs cleared on truncation");
 RESET();check(!express_gpu_gl_tex_sub_image_2d_payload_layout(NULL,n,&ot,&ol,&ox,&oy,&ow,&oh,&of,&oty,&on),"null payload rejected");check(CLEARED(),"outputs cleared on null");
#define MISS(desc,clear,...) do{RESET();check(!express_gpu_gl_tex_sub_image_2d_payload_layout(p,n,__VA_ARGS__),desc);check((clear),"all supplied outputs cleared");}while(0)
 MISS("missing target",ol==0&&ox==0&&oy==0&&ow==0&&oh==0&&of==0&&oty==0&&on==0,NULL,&ol,&ox,&oy,&ow,&oh,&of,&oty,&on);
 MISS("missing level",ot==0&&ox==0&&oy==0&&ow==0&&oh==0&&of==0&&oty==0&&on==0,&ot,NULL,&ox,&oy,&ow,&oh,&of,&oty,&on);
 MISS("missing xoffset",ot==0&&ol==0&&oy==0&&ow==0&&oh==0&&of==0&&oty==0&&on==0,&ot,&ol,NULL,&oy,&ow,&oh,&of,&oty,&on);
 MISS("missing yoffset",ot==0&&ol==0&&ox==0&&ow==0&&oh==0&&of==0&&oty==0&&on==0,&ot,&ol,&ox,NULL,&ow,&oh,&of,&oty,&on);
 MISS("missing width",ot==0&&ol==0&&ox==0&&oy==0&&oh==0&&of==0&&oty==0&&on==0,&ot,&ol,&ox,&oy,NULL,&oh,&of,&oty,&on);
 MISS("missing height",ot==0&&ol==0&&ox==0&&oy==0&&ow==0&&of==0&&oty==0&&on==0,&ot,&ol,&ox,&oy,&ow,NULL,&of,&oty,&on);
 MISS("missing format",ot==0&&ol==0&&ox==0&&oy==0&&ow==0&&oh==0&&oty==0&&on==0,&ot,&ol,&ox,&oy,&ow,&oh,NULL,&oty,&on);
 MISS("missing type",ot==0&&ol==0&&ox==0&&oy==0&&ow==0&&oh==0&&of==0&&on==0,&ot,&ol,&ox,&oy,&ow,&oh,&of,NULL,&on);
 MISS("missing buf_len",ot==0&&ol==0&&ox==0&&oy==0&&ow==0&&oh==0&&of==0&&oty==0,&ot,&ol,&ox,&oy,&ow,&oh,&of,&oty,NULL);
#undef MISS
#undef RESET
#undef CLEARED
 if(failures){fprintf(stderr,"%d/%d checks failed\n",failures,checks);return 1;}
 printf("bounded TexSubImage2D payload contract: %d checks passed\n",checks);return 0;
}
