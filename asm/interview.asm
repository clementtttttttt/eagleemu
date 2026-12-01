org 0
cpu 8086
;cpu 186

db "SG"
dw end_f-start_f
dw 0
dw codeSeg

;START definitions
;END definitions

start_f:

start:
	cli

	call iolib_setup
	call sd_cold_init

		call clear_screen

read_slide:
	mov ax, datSeg
	mov es, ax
	mov di, SD_READ_BUF
	xor dx, dx
	mov ax, 55 

	call sd_read_block
	
	mov bx, 0x0404
	call setcpos
	mov si, SD_READ_BUF
	call putstring
	
	
	sti
	jmp $

; dx:ax = 32-bit byte offset
; es:di = 512-byte destination
sd_read_block:
	push ax
	push bx
	push cx
	push dx
	push si
	push di
	push ds
	push es

	mov [cs:SD_BLOCK_DST_SEG], es
	mov [cs:SD_BLOCK_DST_OFF], di

	mov bx, ax
	and bx, 0x01ff
	mov [cs:SD_BLOCK_REM], bx

	mov cx, 9
.shift:
	shr dx, 1
	rcr ax, 1
	loop .shift

	mov [cs:SD_BLOCK_LBA_LO], ax
	mov [cs:SD_BLOCK_LBA_HI], dx

	cmp bx, 0
	jne .unaligned

	mov ax, [cs:SD_BLOCK_DST_SEG]
	mov es, ax
	mov di, [cs:SD_BLOCK_DST_OFF]
	mov dx, [cs:SD_BLOCK_LBA_HI]
	mov ax, [cs:SD_BLOCK_LBA_LO]
	call sd_read_sector
	jmp .done

.unaligned:
	mov ax, cs
	mov ds, ax
	mov es, ax
	mov di, SD_BLOCK_BUF
	mov dx, [cs:SD_BLOCK_LBA_HI]
	mov ax, [cs:SD_BLOCK_LBA_LO]
	call sd_read_sector

	mov cx, 512
	sub cx, [cs:SD_BLOCK_REM]
	mov si, SD_BLOCK_BUF
	add si, [cs:SD_BLOCK_REM]
	mov ax, [cs:SD_BLOCK_DST_SEG]
	mov es, ax
	mov di, [cs:SD_BLOCK_DST_OFF]
	mov ax, cs
	mov ds, ax
	cld
	rep movsb

	mov ax, cs
	mov ds, ax
	mov es, ax
	mov di, SD_BLOCK_BUF
	mov dx, [cs:SD_BLOCK_LBA_HI]
	mov ax, [cs:SD_BLOCK_LBA_LO]
	add ax, 1
	adc dx, 0
	call sd_read_sector

	mov cx, [cs:SD_BLOCK_REM]
	mov si, SD_BLOCK_BUF
	mov ax, [cs:SD_BLOCK_DST_SEG]
	mov es, ax
	mov di, [cs:SD_BLOCK_DST_OFF]
	add di, 512
	sub di, [cs:SD_BLOCK_REM]
	mov ax, cs
	mov ds, ax
	cld
	rep movsb

.done:
	pop es
	pop ds
	pop di
	pop si
	pop dx
	pop cx
	pop bx
	pop ax
	ret


test:
	db "hello_world",0



%include "iolib.asm"
CURR_SLIDE dw 0
SD_CACHE_LO dw 0
SD_CACHE_HI dw 0
SD_CACHE_VALID db 0
SD_READ_BUF: times 2000 db 0
SD_BYTE_BUF: times 512 db 0
SD_BLOCK_BUF: times 512 db 0
SD_BLOCK_DST_SEG dw 0
SD_BLOCK_DST_OFF dw 0
SD_BLOCK_REM dw 0
SD_BLOCK_LBA_LO dw 0
SD_BLOCK_LBA_HI dw 0

end_f:

db "RN"
dw start
dw codeSeg

