[ORG 0x7C00]
[BITS 16]

start:
    cli
    xor ax, ax
    mov ds, ax
    mov ss, ax
    mov es, ax
    mov sp, 0x7c00

    ; load sector 2 into 0000:1000 (safe area)
    mov bx, 0x1000       ; offset 0x1000
    mov ah, 0x02         ; int13: read sectors
    mov al, 0x01         ; read 1 sector
    mov ch, 0x00         ; cylinder 0
    mov cl, 0x02         ; sector 2
    mov dh, 0x00         ; head 0
    ; DL is left as BIOS-provided boot drive

    int 0x13
    jc disk_error

    ; jump to the loaded stage2
    jmp 0x0000:0x1000

disk_error:
    mov si, msg
.print:
    lodsb
    or al, al
    jz .hang
    mov ah, 0x0E
    mov bh, 0
    int 0x10
    jmp .print

.hang:
    cli
    hlt
    jmp .hang

msg db "Disk read error", 0

times 510-($-$$) db 0
dw 0xAA55
