#pragma once
#include <openssl/hmac.h>
#define MBEDTLS_MD_SHA256 1
using mbedtls_md_info_t=int;
inline const int*mbedtls_md_info_from_type(int){static int i=1;return &i;}
inline int mbedtls_md_hmac(const int*,const unsigned char*k,size_t kl,
                          const unsigned char*p,size_t n,unsigned char*out){
 unsigned int length=0;
 return HMAC(EVP_sha256(),k,int(kl),p,n,out,&length)&&length==32?0:-1;
}
