org 0
cpu 8086
;cpu 186

db "SG"
dw end_f-start_f
dw 0
dw codeSeg

start_f:

start:



end_f:


db "RN"
dw start
dw codeSeg


%include "iolib.asm"
