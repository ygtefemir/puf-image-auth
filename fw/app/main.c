#include <stdio.h>
#include <inttypes.h>
#include <unistd.h>
#include "p256-m.h"
#include "system.h"
#include "altera_avalon_pio_regs.h"
#include "sys/alt_alarm.h" //for hal ticks

#define SLEEP_TIME 200 //micro seconds
#define CYCLE_TIME 20
#define COUNTER PIO_COUNT_BASE
#define CONTROLLER PIO_CTRL_BASE
#define register_write(x,y) IOWR_ALTERA_AVALON_PIO_DATA(x,y) 
#define register_read(x) IORD_ALTERA_AVALON_PIO_DATA(x) 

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

    uint32_t start_key = alt_nticks();
    int8_t key_pair = p256_gen_keypair(d,Q);
    uint32_t finish_key = alt_nticks();

    if(key_pair<0){printf("Gen erorr"); return 0;}

    uint8_t sig[64]; // r|s

    //Merhaba
    uint8_t hash[32] = {0x7f,0xdc,0x9f,0x47,0x17,0xc5,0xfe,0x66,0xdf,0x28,0x6c,0x70,0x0f,0xab,0x96,0x9b,0x4d,0x62,0x09,0xd0,0x3a,0xa8,0x46,0x24,0xc5,0xf8,0xf5,0x8c,0x17,0xc9,0xc0,0x58};

    uint32_t start_sign = alt_nticks(); //gets ticks since from the start

    int8_t sign = p256_ecdsa_sign(sig,d,hash,32);

    uint32_t finish_sign = alt_nticks();

    uint32_t diff_sign = (finish_sign-start_sign) * 1000 / alt_ticks_per_second(); //ms difference
    uint32_t diff_key = (finish_key-start_key) * 1000 / alt_ticks_per_second();
    
    if(sign < 0){printf("Sign Error, code %d",sign); return 0;}

    uint32_t start_verify = alt_nticks();
    int verify = p256_ecdsa_verify(sig,Q,hash,32);
    uint32_t finish_verify = alt_nticks();

    uint32_t diff_verify = (finish_verify-start_verify) * 1000 / alt_ticks_per_second();
    if(verify<0) {printf("Verify error, code %d",verify); return 0;};


    printf("All done \n");
    printf("priv key : \n");
    print(d,32);
    printf("pub key : \n");
    print(Q,64);
    printf("sig : \n");
    print(sig,64);
    printf("imza farki : %"PRIu32" (ms)\n",diff_sign);
    printf("anahtar farki : %"PRIu32" (ms)\n",diff_key);
    printf("onaylama suresi : %"PRIu32" (ms)\n",diff_verify);

    //RO CONTROL (controller[0] = en , controller[1] = clr)
    register_write(CONTROLLER, 2); //en 0 clr 1 counter 0 olması için
    register_write(CONTROLLER,0);
    for(int i=1; i<(CYCLE_TIME+1); i++){
        register_write(CONTROLLER,1); //en 1 clr 0
        usleep(SLEEP_TIME);
        register_write(CONTROLLER,0); //sayma tamam
        uint32_t counted = register_read(COUNTER);
        printf("counter %d = %"PRIu32" \n",i,counted);
        printf("frekans %d = %"PRIu32" khz \n",i, counted*1000/SLEEP_TIME);
        register_write(CONTROLLER,2); // en 0 clr 1
        register_write(CONTROLLER,0); //en 0 clr 0 sıfırlama sonrası ara bekleme (tutarlılık için)
    }

}