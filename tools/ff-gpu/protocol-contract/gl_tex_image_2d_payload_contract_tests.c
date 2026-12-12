#include "express-gpu/express_gpu_gl_tex_image_2d_payload.h"
#include <stdio.h>
#include <string.h>
static int checks, failures;
static void check(int ok,const char *msg){++checks;if(!ok){++failures;fprintf(stderr,"FAIL: %s\n",msg);}}
static void record(unsigned char *p,uint32_t a,int32_t b,int32_t c,int32_t d,int32_t e,int32_t f,uint32_t g,uint32_t h,int32_t i){
 size_t o=0;
#define PUT(x) do{memcpy(p+o,&(x),sizeof(x));o+=sizeof(x);}while(0)
 PUT(a);PUT(b);PUT(c);PUT(d);PUT(e);PUT(f);PUT(g);PUT(h);PUT(i);
#undef PUT
}
#define RESET() do{ot=UINT32_MAX;ol=1;oi=2;ow=3;oh=4;ob=5;of=UINT32_MAX;oy=UINT32_MAX;on=6;}while(0)
#define CLEARED() (ot==0&&ol==0&&oi==0&&ow==0&&oh==0&&ob==0&&of==0&&oy==0&&on==0)
int main(void){
 const size_t n=EXPRESS_GPU_GL_TEX_IMAGE_2D_PAYLOAD_BYTES;
 unsigned char storage[EXPRESS_GPU_GL_TEX_IMAGE_2D_PAYLOAD_BYTES+8];unsigned char *p=storage+1;
 uint32_t target=0x0DE1,format=0x80E1,type=0x1401,ot=0,of=0,oy=0;
 int32_t level=-3,internalformat=-4,width=1920,height=1080,border=-1,buf_len=INT32_MAX;
 int32_t ol=0,oi=0,ow=0,oh=0,ob=0,on=0;
 memset(storage,0xA5,sizeof(storage));record(p,target,level,internalformat,width,height,border,format,type,buf_len);
 memset(p+n,0x5A,sizeof(storage)-n-1);
 check(n==36,"fixed header is 36 bytes");
 check(express_gpu_gl_tex_image_2d_payload_layout(p,n,&ot,&ol,&oi,&ow,&oh,&ob,&of,&oy,&on),"unaligned exact-size decode");
 check(ot==target&&ol==level&&oi==internalformat&&ow==width&&oh==height&&ob==border&&of==format&&oy==type&&on==buf_len,"field order and values");
 RESET();check(express_gpu_gl_tex_image_2d_payload_layout(p,sizeof(storage)-1,&ot,&ol,&oi,&ow,&oh,&ob,&of,&oy,&on),"descriptor tail accepted");
 check(ot==target&&ol==level&&oi==internalformat&&ow==width&&oh==height&&ob==border&&of==format&&oy==type&&on==buf_len,"descriptor tail ignored");
 record(p,UINT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN,INT32_MAX,INT32_MIN,UINT32_C(0x80000001),UINT32_MAX,INT32_MAX);
 check(express_gpu_gl_tex_image_2d_payload_layout(p,n,&ot,&ol,&oi,&ow,&oh,&ob,&of,&oy,&on),"signed boundaries decode");
 check(ot==UINT32_MAX&&ol==INT32_MIN&&oi==INT32_MAX&&ow==INT32_MIN&&oh==INT32_MAX&&ob==INT32_MIN&&of==UINT32_C(0x80000001)&&oy==UINT32_MAX&&on==INT32_MAX,"signed boundaries and enum bits preserved");
 RESET();check(!express_gpu_gl_tex_image_2d_payload_layout(p,n-1,&ot,&ol,&oi,&ow,&oh,&ob,&of,&oy,&on),"truncated header rejected");check(CLEARED(),"outputs cleared on truncation");
 RESET();check(!express_gpu_gl_tex_image_2d_payload_layout(NULL,n,&ot,&ol,&oi,&ow,&oh,&ob,&of,&oy,&on),"null payload rejected");check(CLEARED(),"outputs cleared on null");
#define CHECK_MISSING(description, cleared, ...) do{RESET();check(!express_gpu_gl_tex_image_2d_payload_layout(p,n,__VA_ARGS__),description);check((cleared),"all supplied outputs cleared");}while(0)
 CHECK_MISSING("missing target", (ol==0&&oi==0&&ow==0&&oh==0&&ob==0&&of==0&&oy==0&&on==0), NULL,&ol,&oi,&ow,&oh,&ob,&of,&oy,&on);
 CHECK_MISSING("missing level", (ot==0&&oi==0&&ow==0&&oh==0&&ob==0&&of==0&&oy==0&&on==0), &ot,NULL,&oi,&ow,&oh,&ob,&of,&oy,&on);
 CHECK_MISSING("missing internalformat", (ot==0&&ol==0&&ow==0&&oh==0&&ob==0&&of==0&&oy==0&&on==0), &ot,&ol,NULL,&ow,&oh,&ob,&of,&oy,&on);
 CHECK_MISSING("missing width", (ot==0&&ol==0&&oi==0&&oh==0&&ob==0&&of==0&&oy==0&&on==0), &ot,&ol,&oi,NULL,&oh,&ob,&of,&oy,&on);
 CHECK_MISSING("missing height", (ot==0&&ol==0&&oi==0&&ow==0&&ob==0&&of==0&&oy==0&&on==0), &ot,&ol,&oi,&ow,NULL,&ob,&of,&oy,&on);
 CHECK_MISSING("missing border", (ot==0&&ol==0&&oi==0&&ow==0&&oh==0&&of==0&&oy==0&&on==0), &ot,&ol,&oi,&ow,&oh,NULL,&of,&oy,&on);
 CHECK_MISSING("missing format", (ot==0&&ol==0&&oi==0&&ow==0&&oh==0&&ob==0&&oy==0&&on==0), &ot,&ol,&oi,&ow,&oh,&ob,NULL,&oy,&on);
 CHECK_MISSING("missing type", (ot==0&&ol==0&&oi==0&&ow==0&&oh==0&&ob==0&&of==0&&on==0), &ot,&ol,&oi,&ow,&oh,&ob,&of,NULL,&on);
 CHECK_MISSING("missing buf_len", (ot==0&&ol==0&&oi==0&&ow==0&&oh==0&&ob==0&&of==0&&oy==0), &ot,&ol,&oi,&ow,&oh,&ob,&of,&oy,NULL);
#undef CHECK_MISSING
#undef RESET
#undef CLEARED
 if(failures){fprintf(stderr,"%d/%d checks failed\n",failures,checks);return 1;}
 printf("bounded TexImage2D payload contract: %d checks passed\n",checks);return 0;
}
