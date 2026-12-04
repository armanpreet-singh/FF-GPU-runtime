#include "express-gpu/express_gpu_gl_string_payload.h"
#include <string.h>

int express_gpu_gl_cstring_array_size(const void *data,size_t available,int32_t count,size_t *encoded)
{
 const unsigned char *bytes=(const unsigned char *)data; size_t offset=0;
 if(encoded==NULL)return 0;
 *encoded=0;
 if(count<0)return 0;
 if(count==0)return 1;
 if(bytes==NULL||(size_t)count>available)return 0;
 for(int32_t i=0;i<count;++i){
  const unsigned char *term=(const unsigned char *)memchr(bytes+offset,'\0',available-offset);
  if(term==NULL)return 0;
  offset=(size_t)(term-bytes)+1;
 }
 *encoded=offset;return 1;
}
int express_gpu_gl_parse_cstring_array(const void *data,size_t available,int32_t count,const char **strings,size_t capacity,size_t *encoded)
{
 const unsigned char *bytes=(const unsigned char *)data;size_t parsed=0,offset=0;
 if(encoded==NULL)return 0;
 *encoded=0;
 if(!express_gpu_gl_cstring_array_size(data,available,count,&parsed))return 0;
 if(count==0)return 1;
 if(strings==NULL||(size_t)count>capacity)return 0;
 for(int32_t i=0;i<count;++i){
  const unsigned char *term=(const unsigned char *)memchr(bytes+offset,'\0',available-offset);
  strings[i]=(const char *)(bytes+offset);
  offset=(size_t)(term-bytes)+1;
 }
 *encoded=parsed;return 1;
}
int express_gpu_gl_length_prefixed_string_array_sizes(const void *data,size_t available,int32_t count,size_t *encoded,size_t *storage)
{
 const unsigned char *bytes=(const unsigned char *)data;size_t offset,output=0;
 if(encoded==NULL||storage==NULL)return 0;
 *encoded=0;*storage=0;
 if(count<0)return 0;
 if(count==0)return 1;
 if(bytes==NULL||(size_t)count>available/sizeof(int32_t))return 0;
 offset=(size_t)count*sizeof(int32_t);
 for(int32_t i=0;i<count;++i){
  int32_t length;size_t n;
  memcpy(&length,bytes+(size_t)i*sizeof(length),sizeof(length));
  if(length>=0){
   n=(size_t)length;
   if(n>available-offset)return 0;
   offset+=n;
  }else{
   const unsigned char *term=(const unsigned char *)memchr(bytes+offset,'\0',available-offset);
   if(term==NULL)return 0;
   n=(size_t)(term-(bytes+offset));offset+=n+1;
  }
  if(n>(size_t)INT32_MAX||output>(size_t)-1-n-1)return 0;
  output+=n+1;
 }
 *encoded=offset;*storage=output;return 1;
}
int express_gpu_gl_copy_length_prefixed_string_array(const void *data,size_t available,int32_t count,int32_t *lengths,size_t lengths_cap,const char **strings,size_t strings_cap,char *storage,size_t storage_cap,size_t *encoded)
{
 const unsigned char *bytes=(const unsigned char *)data;size_t required_encoded=0,required_storage=0,input_offset,output_offset=0;
 if(encoded==NULL)return 0;
 *encoded=0;
 if(!express_gpu_gl_length_prefixed_string_array_sizes(data,available,count,&required_encoded,&required_storage))return 0;
 if(count==0)return 1;
 if(lengths==NULL||strings==NULL||storage==NULL||(size_t)count>lengths_cap||(size_t)count>strings_cap||required_storage>storage_cap)return 0;
 input_offset=(size_t)count*sizeof(int32_t);
 for(int32_t i=0;i<count;++i){
  int32_t length;size_t n,advance;
  memcpy(&length,bytes+(size_t)i*sizeof(length),sizeof(length));
  if(length>=0){n=(size_t)length;advance=n;}
  else{
   const unsigned char *term=(const unsigned char *)memchr(bytes+input_offset,'\0',available-input_offset);
   n=(size_t)(term-(bytes+input_offset));advance=n+1;
  }
  lengths[i]=(int32_t)n;strings[i]=storage+output_offset;
  if(n!=0)memcpy(storage+output_offset,bytes+input_offset,n);
  storage[output_offset+n]='\0';
  input_offset+=advance;output_offset+=n+1;
 }
 *encoded=required_encoded;return 1;
}
