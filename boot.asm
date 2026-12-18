[org 0x7c00]
[bits 16]

KERNEL_OFFSET  equ 0x1000
KERNEL_SECTORS equ 48        ; до 24 КБ
FB_INFO        equ 0x8400    ; [0]=addr [4]=w [8]=h [12]=pitch [16]=bpp
VBE_INFO       equ 0x8000
VBE_MODE       equ 0x8200

start:
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7c00

    mov [BOOT_DRIVE], dl

    ; ---- VBE: узнать информацию о контроллере ----
    mov ax, 0x4F00
    mov di, VBE_INFO
    int 0x10
    cmp ax, 0x004F
    jne vbe_error

    ; ---- VBE: инфо о режиме 0x118 (1024x768x32) ----
    mov ax, 0x4F01
    mov cx, 0x118
    mov di, VBE_MODE
    int 0x10
    cmp ax, 0x004F
    jne vbe_error

    ; ---- VBE: установить режим + linear framebuffer ----
    mov ax, 0x4F02
    mov bx, 0x118 | 0x4000
    int 0x10
    cmp ax, 0x004F
    jne vbe_error

    ; ---- сохранить параметры фреймбуфера ----
    ; ---- сохранить параметры фреймбуфера ----
    mov eax, [VBE_MODE + 0x28]
    mov [FB_INFO + 0], eax

    movzx eax, word [VBE_MODE + 0x12]
    mov [FB_INFO + 4], eax

    movzx eax, word [VBE_MODE + 0x14]
    mov [FB_INFO + 8], eax

    movzx eax, word [VBE_MODE + 0x10]
    mov [FB_INFO + 12], eax

    movzx eax, byte [VBE_MODE + 0x19]
    mov [FB_INFO + 16], eax

    ; ---- RGB masks ----
    mov al, [VBE_MODE + 0x1F]
    mov [FB_INFO + 20], al

    mov al, [VBE_MODE + 0x20]
    mov [FB_INFO + 21], al

    mov al, [VBE_MODE + 0x21]
    mov [FB_INFO + 22], al

    mov al, [VBE_MODE + 0x23]
    mov [FB_INFO + 23], al

    mov al, [VBE_MODE + 0x25]
    mov [FB_INFO + 24], al

    mov al, [VBE_MODE + 0x24]
    mov [FB_INFO + 25], al

    jmp vbe_ok

vbe_error:
    mov ah, 0x0e
    mov al, 'V'
    int 0x10
    jmp $

vbe_ok:
    mov bx, KERNEL_OFFSET
    mov dh, KERNEL_SECTORS
    mov dl, [BOOT_DRIVE]
    call disk_load

    in  al, 0x92
    or  al, 2
    out 0x92, al

    cli
    lgdt [gdt_descriptor]
    mov eax, cr0
    or  eax, 1
    mov cr0, eax
    jmp CODE_SEG:init_pm

disk_load:
    push dx
    mov ah, 0x02
    mov al, dh
    mov ch, 0
    mov dh, 0
    mov cl, 2
    int 0x13
    jc  disk_error
    pop dx
    ret

disk_error:
    mov ah, 0x0e
    mov al, 'D'
    int 0x10
    jmp $

BOOT_DRIVE: db 0

gdt_start:
    dd 0, 0
gdt_code:
    dw 0xffff
    dw 0
    db 0
    db 10011010b
    db 11001111b
    db 0
gdt_data:
    dw 0xffff
    dw 0
    db 0
    db 10010010b
    db 11001111b
    db 0
gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start

[bits 32]
init_pm:
    mov ax, DATA_SEG
    mov ds, ax
    mov ss, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    ; в init_pm заменить:
    mov ebp, 0x900000        ; было 0x90000
    mov esp, ebp
    call KERNEL_OFFSET
    jmp $

times 510-($-$$) db 0
dw 0xaa55