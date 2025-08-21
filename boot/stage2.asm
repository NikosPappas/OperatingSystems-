[org 0x1000]
bits 16

start:
    cli

    ; 1. Load GDT
    lgdt [gdt_descriptor]

    ; 2. Enable A20 (simple fast A20 gate method)
    in   al, 0x92
    or   al, 00000010b
    out  0x92, al

    ; 3. Enter protected mode: set PE bit in CR0
    mov eax, cr0
    or  eax, 1
    mov cr0, eax

    ; 4. Far jump to flush prefetch and load CS with 32-bit selector
    jmp CODE_SEL:pm_entry

; -------------------------
; GDT (must be in memory < 1MB, so keep it here in stage2)
gdt_start:
    dq 0x0000000000000000        ; null descriptor
    dq 0x00CF9A000000FFFF        ; code segment: base=0, limit=4GB
    dq 0x00CF92000000FFFF        ; data segment: base=0, limit=4GB
gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1   ; size
    dd gdt_start                 ; linear base address

; -------------------------
; Now in 32-bit protected mode
BITS 32
pm_entry:
    ; Load flat data segments
    mov ax, DATA_SEL
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x90000

    ; --------------------------
    ; Print a string to VGA memory
    mov esi, hello          ; string pointer
    mov edi, 0xb8000        ; VGA buffer start
    mov al, 0x1F            ; attribute: white-on-blue

.print_loop:
    lodsb                   ; load byte from [esi] into al
    or al, al
    jz .done
    mov ah, byte [esp+0]    ; <-- don't touch stack, we set attribute manually
    mov ah, 0x1F            ; attribute in high byte
    stosw                   ; write AX to [edi] and advance edi
    jmp .print_loop

.done:
    cli
    hlt
    jmp .done


hello db "Hello from 32-bit protected mode!", 0
;-------------
; Selectors (offsets in GDT)
CODE_SEL equ 0x08
DATA_SEL equ 0x10
