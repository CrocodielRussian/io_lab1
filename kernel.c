#include "kernel.h"

typedef unsigned char uint8_t;
typedef unsigned int uint32_t;
typedef uint32_t size_t;

#define NUM2CH(num) ((char)num + 48) 

void println(const char*);
void putchar(char);
void puts(const char*);
char getchar();
void get_spi_spec_vers();
void get_num_counter();
void print_int(int);
void get_details_num_counter(int);
void shutdown();

extern char __bss[], __bss_end[], __stack_top[];

struct sbiret sbi_call(long arg0, long arg1, long arg2, long arg3, long arg4,
                       long arg5, long fid, long eid) {
    register long a0 __asm__("a0") = arg0;
    register long a1 __asm__("a1") = arg1;
    register long a2 __asm__("a2") = arg2;
    register long a3 __asm__("a3") = arg3;
    register long a4 __asm__("a4") = arg4;
    register long a5 __asm__("a5") = arg5;
    register long a6 __asm__("a6") = fid;
    register long a7 __asm__("a7") = eid;

    __asm__ __volatile__("ecall"
                         : "=r"(a0), "=r"(a1)
                         : "r"(a0), "r"(a1), "r"(a2), "r"(a3), "r"(a4), "r"(a5),
                           "r"(a6), "r"(a7)
                         : "memory");
    return (struct sbiret){.error = a0, .value = a1};
}

void putchar(char ch) {
    sbi_call(ch, 0, 0, 0, 0, 0, 0, 0x1);
}

char getchar() {
    struct sbiret ret;

    do{
        ret = sbi_call(0, 0, 0, 0, 0, 0, 0, 0x2);
    }while(ret.error == -1);
    
    return (char)ret.error;
}

void get_spi_spec_vers() {
    struct sbiret ret;

    ret = sbi_call(0, 0, 0, 0, 0, 0, 0, 0x10);
    
    long version = ret.value;
    
    unsigned int major = (version >> 24) & 0x7F;
    unsigned int minor = version & 0xFFFFFF; 
    
    putchar(NUM2CH(major));
    putchar('.');
    putchar(NUM2CH(minor));
    putchar('\n');
}


void get_num_counter(){
    struct sbiret ret;

    ret = sbi_call(0, 0, 0, 0, 0, 0, 0, 0x504D55);
    
    print_int(ret.value);
    putchar('\n');
}

void get_details_num_counter(int num){
    struct sbiret ret;

    ret = sbi_call(num, 0, 0, 0, 0, 0, 1, 0x504D55);

    if (ret.error) {
        puts("SBI call failed: \n");
        print_int(ret.error);
        putchar('\n');
        return;
    }

    unsigned long counter_info = ret.value;

    uint32_t csr     = counter_info & 0xFFF;              
    uint8_t width    = (counter_info >> 12) & 0x3F;      
    uint8_t type     = (counter_info >> (sizeof(unsigned long)*8 - 1)) & 0x1;

    puts("Counter Details:\n");
    puts("CSR: ");
    print_int(csr);
    putchar('\n');
    puts("Width: ");   
    print_int(width + 1);
    putchar('\n');
    puts("Type: ");
    type ? println("Firmware") : println("Hardware");

}

void shutdown() {
    sbi_call(0, 0, 0, 0, 0, 0, 0, 8);
}

void print_int(int number){
    if(number < 0) {
        putchar('-');
        number *= -1;
    }
    if (number >= 10) {
        print_int(number / 10);
    }
    putchar(NUM2CH(number % 10));
}

void println(const char* s) {
    puts(s);
    putchar('\n');
}

void puts(const char* s) {
    while (*s) {
        putchar(*s++);
    }
}

void kernel_main(void) {
    puts("1. Get SBI specification version\n");
    puts("2. Get number of counters\n");
    puts("3. Get details of a counter\n");
    puts("4. System Shutdown\n");

    do {
        char x = getchar();
        putchar(x);
        putchar('\n');
        switch(x){
            case '1': 
                get_spi_spec_vers();
                break;
            case '2': 
                get_num_counter();
                break;
            case '3':
                char x = getchar();
                get_details_num_counter(x - '0');
                break;
            case '4': shutdown();
            break;
        } 
    } while(1);

    for (;;);
}

__attribute__((section(".text.boot")))
__attribute__((naked))
void boot(void) {
    __asm__ __volatile__(
        "mv sp, %[stack_top]\n" // Устанавливаем указатель стека
        "j kernel_main\n"       // Переходим к функции main ядра
        :
        : [stack_top] "r" (__stack_top) // Передаём верхний адрес стека в виде %[stack_top]
    );
}