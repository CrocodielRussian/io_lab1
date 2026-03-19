.section .text
.globl _start
_start:
    # Инициализация стека
    la sp, _stack_top
    
    # Вызов main
    call main
    
    # Завершение работы
    j .