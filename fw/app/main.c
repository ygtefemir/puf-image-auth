#include "p256-m.h"
#include <stdio.h>
#include <inttypes.h>
#include "sys/alt_alarm.h" //for hal ticks

//TODO CHANGE RAND

void print(uint8_t *v, unsigned size){
    for(unsigned i = 0; i<size; i++){
        printf("%02x",v[i]);
    }
    printf("\n");
}


int main(){
    printf("Begin \n");
    uint8_t d[32], Q[64];
    if(p256_gen_keypair(d,Q)<0){printf("Gen erorr"); return 0;}

    uint8_t sig[64]; // r|s

    //Merhaba
    uint8_t hash[32] = {0x7f,0xdc,0x9f,0x47,0x17,0xc5,0xfe,0x66,0xdf,0x28,0x6c,0x70,0x0f,0xab,0x96,0x9b,0x4d,0x62,0x09,0xd0,0x3a,0xa8,0x46,0x24,0xc5,0xf8,0xf5,0x8c,0x17,0xc9,0xc0,0x58};

    uint32_t start = alt_nticks(); //gets ticks since from the start

    int sign = p256_ecdsa_sign(sig,d,hash,32);

    uint32_t finish = alt_nticks();

    uint32_t diff = (finish-start) * 1000 / alt_ticks_per_second(); //ms difference
    if(sign < 0){printf("Sign Error, code %d",sign); return 0;}

    int verify = p256_ecdsa_verify(sig,Q,hash,32);

    if(verify<0) {printf("Verify error, code %d",verify); return 0;};


    printf("All done \n");
    printf("priv key : \n");
    print(d,32);
    printf("pub key : \n");
    print(Q,64);
    printf("sig : \n");
    print(sig,64);
    printf("imza farki : %"PRIu32" (ms)\n",diff);

}