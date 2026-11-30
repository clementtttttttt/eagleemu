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
	

	mov ax, datSeg
	mov es, ax
	mov di, SD_READ_BUF
	xor dx, dx
	xor ax, ax 

	call sd_read_sector
	xor bx, bx
	mov si, SD_READ_BUF
	call putstring
	jmp $


test:
	db "hello_world",0



%include "iolib.asm"
SD_READ_BUF: times 2000 db 0

end_f:

db "RN"
dw start
dw codeSeg

