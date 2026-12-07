/*
 *  Uzebox Kernel
 *  Copyright (C) 2008-2009 Alec Bourque
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 *  Uzebox is a reserved trade mark
*/

/*
	Changes
	---------------------------------------------
	See http://code.google.com/p/uzebox/source/browse/trunk/README.txt
*/

#include <avr/io.h>
#include "defines.h"

;
; Global assembly delay macro for 0 to 1535 cycles
; Parameters: reg = Registerto use in inner loop (will be destroyed)
;             clocks = CPU clocks to wait
;
.macro WAIT reg, clocks
.if     (\clocks) >= 768
	ldi   \reg,    0
	dec   \reg
	brne  .-4
.endif
.if     ((\clocks) % 768) >= 9
	ldi   \reg,    ((\clocks) % 768) / 3
	dec   \reg
	brne  .-4
.if     ((\clocks) % 3) == 2
	rjmp  .
.elseif ((\clocks) % 3) == 1
	nop
.endif
.elseif ((\clocks) % 768) == 8
	lpm   \reg,    Z
	lpm   \reg,    Z
	rjmp  .
.elseif ((\clocks) % 768) == 7
	lpm   \reg,    Z
	rjmp  .
	rjmp  .
.elseif ((\clocks) % 768) == 6
	lpm   \reg,    Z
	lpm   \reg,    Z
.elseif ((\clocks) % 768) == 5
	lpm   \reg,    Z
	rjmp  .
.elseif ((\clocks) % 768) == 4
	rjmp  .
	rjmp  .
.elseif ((\clocks) % 768) == 3
	lpm   \reg,    Z
.elseif ((\clocks) % 768) == 2
	rjmp  .
.elseif ((\clocks) % 768) == 1
	nop
.endif
.endm

;Public methods
.global TIMER1_COMPA_vect
.global TIMER1_COMPB_vect
.global GetVsyncFlag
.global ClearVsyncFlag
.global ReadJoypad
.global ReadJoypadExt
.global SoftReset
.global WriteEeprom
.global ReadEeprom
.global WaitUs
.global SetUserPreVsyncCallback
.global SetUserPostVsyncCallback
.global UartInitRxBuffer
.global IsRunningInEmulator
.global GetVsyncCounter
.global ClearVsyncCounter
.global SetVsyncCounter

;Public variables
.global sync_pulse
.global sync_phase
.global sync_flags
.global joypad1_status_lo
.global joypad2_status_lo
.global joypad1_status_hi
.global joypad2_status_hi
.global first_render_line
.global render_lines_count


;Includes the video mode selected by
;the -DVIDEO_MODE compile switch
#include VMODE_ASM_SOURCE

.section .bss
	.align 1

	sync_phase:  .space 1	;0=vsync, 1=hsync
	sync_pulse:	 .space 1	;scanline counter
	sync_flags:  .space 1	;b0: vsync flag, set at 60Hz when video frame rendered
							;b1: current field (0=odd, 1=even)

	pre_vsync_user_callback:  .space 2 ;pointer to function
	post_vsync_user_callback: .space 2 ;pointer to function

	first_render_line:		.space 1
	render_lines_count: 	.space 1

	
	;last read results of joypads
	joypad1_status_lo:	.space 1
						.space 1
	joypad1_status_hi:	.space 1
						.space 1

	joypad2_status_lo:	.space 1
						.space 1
	joypad2_status_hi:	.space 1
						.space 1

	vsync_counter:		.space 2
	
#if TRUE_RANDOM_GEN == 1
	random_value:			.space 2
#endif

#if SOUND_STREAM != 0
	.global sound_stream
	.global sound_stream_w
	.global sound_stream_held
	sound_stream:			.space 1	;SOUND_STREAM: bit 0, two samples a line; bit 7, a stream
	sound_stream_w:			.space 2	;the stream's next slot to fill: the read stops there
	sound_stream_held:		.space 1	;set (not 0) when a sample was held there
#endif

.section .text



;***************************************************************************
; Main Video sync interrupt
;***************************************************************************
TIMER1_COMPA_vect:

	; (3 cy IT entry latency)
	; (3 cy JMP)

	push  r0
	push  r1
	push  ZL
	push  ZH
	in    ZH,      _SFR_IO_ADDR(SREG)
	lds   ZL,      _SFR_MEM_ADDR(TCNT1L) ; 0x10 - 0x15 (5 cy jitter)
	push  ZH

	sbrc  ZL,      2
	rjmp  .+8              ; 0x15 ( 5) or 0x14 ( 6)
	sbrc  ZL,      1
	rjmp  .+4              ; 0x13 ( 7) or 0x12 ( 8)
	nop
	rjmp  .                ; 0x11 ( 9) or 0x10 (10)
	sbrs  ZL,      0
	rjmp  .

	; An lds of TCNT1L here would result 0x1E

	;decrement sync pulse counter
	lds ZL,sync_pulse
	dec ZL
	sts sync_pulse,ZL

	;process sync phases
	lds ZH,sync_phase
	sbrc ZH,0
	rjmp sync_hsync
		

;***************************************************
; VSYNC PRE-EQ pulse generation
; Note: TCNT1 should be equal to 
; 0x68 on the cbi
; 0xAC on the sbi
; pulse duration: 68 clocks
;***************************************************		
	cpi ZL,SYNC_EQ_PULSES+SYNC_POST_EQ_PULSES
	brlo sync_eq

	;Set HDRIVE to double rate during VSYNC
	ldi ZH,hi8(HDRIVE_CL_TWICE)
	sts _SFR_MEM_ADDR(OCR1AH),ZH	
	ldi ZH,lo8(HDRIVE_CL_TWICE)
	sts _SFR_MEM_ADDR(OCR1AL),ZH

	bst ZL,0
	cbi _SFR_IO_ADDR(SYNC_PORT),SYNC_PIN	;TCNT1=0x68
	brtc sync_pre_eq_no_sound_update
	ldi ZL,1	;indicate update_sound to generate the SBI for pre-eq
	call update_sound
	rjmp sync_end

sync_pre_eq_no_sound_update:
#if SOUND_STREAM != 0
	call stream_half	;64 cycles: a stream's second sample, compare B for the EQ pulses
#else
	WAIT ZL,64
#endif
	sbi _SFR_IO_ADDR(SYNC_PORT),SYNC_PIN	;TCNT1=0xAC
		
	rjmp sync_end
	
	
;***************************************************
; SYNC EQ pulse generation
; Note: TCNT1 should be equal to 
; 0x68  on the cbi
; 0x36E on the sbi
; low pulse duration: 774 clocks
;***************************************************	
sync_eq:
	cpi ZL,SYNC_POST_EQ_PULSES
	brlo sync_post_eq

	rjmp .
	rjmp .

	cbi _SFR_IO_ADDR(SYNC_PORT),SYNC_PIN ;2

	bst ZL,0
	ldi ZL,4
#if SOUND_STREAM != 0
	brtc sync_eq_b

	call update_sound
	rjmp sync_eq_skip

sync_eq_b:
	call stream_half	;a stream's second sample (compare B gives the sbi)
#else
	brtc sync_eq_skip

	call update_sound
#endif

sync_eq_skip:
	;enable interupt to bring back sync 
	;level instead of wasting cycles
	;in a big wait loop

 	;clear interrupt flag
	ldi ZL,(1<<OCF1B)
	sts _SFR_MEM_ADDR(TIFR1),ZL 
	
	;generate interrupt on match
	;for timer1 compare unit b
	ldi ZL,(1<<OCIE1A)+(1<<OCIE1B)
	sts _SFR_MEM_ADDR(TIMSK1),ZL

	rjmp sync_end

;**********************************************************
; Interrupt that set the sync signal back to .3v
; during VSYNC EQ pulses to recover ~5000 cycles per field
; with interrupt latency conpensation
;**********************************************************
TIMER1_COMPB_vect:
	push  ZL

#if SOUND_STREAM != 0
	;the EQ pulses' compare (STREAM_OCR1B_EQ: 4 cycles earlier for these 4), or a stream's
	;second sample in the blank's hsync lines (STREAM_OCR1B_B): bit 7 of the compare
	lds   ZL,      _SFR_MEM_ADDR(OCR1BL)
	sbrc  ZL,      7
	rjmp  stream_b_isr
#endif

	lds   ZL,      _SFR_MEM_ADDR(TCNT1L) ; 0x28 - 0x2D (5 cy jitter)

	sbrc  ZL,      2
	rjmp  .+8              ; 0x2D ( 5) or 0x2C ( 6)
	sbrc  ZL,      1
	rjmp  .+4              ; 0x2B ( 7) or 0x2A ( 8)
	nop
	rjmp  .                ; 0x29 ( 9) or 0x28 (10)
	sbrs  ZL,      0
	rjmp  .

	ldi   ZL,      (1 << OCIE1A) ; Disable OCIE1B
	nop
	sbi   _SFR_IO_ADDR(SYNC_PORT), SYNC_PIN ; 68
	sts   _SFR_MEM_ADDR(TIMSK1), ZL ; Stop generate interrupt on match

	pop   ZL
	reti



;***************************************************
; SYNC POST EQ pulse generation
; Note: TCNT1 should be equal to 
; 0x68 on the cbi
; 0xAC on the sbi
; pulse cycles: 68 clocks
;***************************************************	
sync_post_eq:	
	rjmp .

	bst ZL,0
	cbi _SFR_IO_ADDR(SYNC_PORT),SYNC_PIN ;2
	brtc sync_post_eq_no_sound_update
	ldi ZL,1	
	call update_sound
	rjmp sync_pre_eq_cont

sync_post_eq_no_sound_update:
#if SOUND_STREAM != 0
	call stream_half	;64 cycles: a stream's second sample
#else
	WAIT ZL,64
#endif

	sbi _SFR_IO_ADDR(SYNC_PORT),SYNC_PIN 

sync_pre_eq_cont:	
	;check if it's the last vsync pulse
	lds ZL,sync_pulse
	cpi ZL,0
	breq .+2 ;skip rjmp
	rjmp sync_end
	
	;update sync flags
	ldi ZL,SYNC_HSYNC_PULSES
	sts sync_pulse,ZL
	ldi ZL,1
	sts sync_phase,ZL

#if SOUND_STREAM != 0
	;the blank's hsync lines: compare B plays a stream's second samples
	ldi ZL,hi8(STREAM_OCR1B_B)
	sts _SFR_MEM_ADDR(OCR1BH),ZL
	ldi ZL,lo8(STREAM_OCR1B_B)
	sts _SFR_MEM_ADDR(OCR1BL),ZL
	ldi ZL,(1<<OCF1B)
	sts _SFR_MEM_ADDR(TIFR1),ZL
	lds ZL,sound_stream
	andi ZL,1
	lsl ZL
	lsl ZL				;OCIE1B (bit 2)
	ori ZL,(1<<OCIE1A)
	sts _SFR_MEM_ADDR(TIMSK1),ZL
#endif

	rjmp sync_end
	
	
sync_hsync:
;***************************************************
; HSYNC pulse generation
; Note: TCNT1 should be equal to 
; 0x68 on the cbi
; 0xF0 on the sbi
; pulse duration: 136 clocks
;***************************************************	

	; Set HDRIVE to normal rate
	ldi ZL,hi8(HDRIVE_CL)
	sts _SFR_MEM_ADDR(OCR1AH),ZL	
	ldi ZL,lo8(HDRIVE_CL)
	sts _SFR_MEM_ADDR(OCR1AL),ZL
	rjmp .

	cbi _SFR_IO_ADDR(SYNC_PORT),SYNC_PIN ;2
	
	ldi ZL,2	;indicate update_sound to generate the SBI for pre-eq
	rjmp .
	call update_sound

	;check if we have reached the first line to render
	ldi ZH,SYNC_HSYNC_PULSES
	lds r0,first_render_line
	sub ZH,r0				
	lds ZL,sync_pulse
	cp ZL,ZH
	brsh no_render

	ldi ZH,SYNC_HSYNC_PULSES
	lds r0,first_render_line
	sub ZH,r0				
	lds r0,render_lines_count
	sub ZH,r0			
	cp ZL,ZH
	brlo no_render

	;push r1-r29
	ldi ZL,29
	clr ZH
push_loop:
	ld r0,Z	;load value from register file
	push r0
	dec ZL
	brne push_loop	

	;timing compensation
	;to insure we always call the video mode 
	;routine at the same cycle	
	WAIT r16,230-(AUDIO_OUT_HSYNC_CYCLES)

	call VMODE_FUNC		;TCNT1=0x234

#if SOUND_STREAM != 0
	;compare B matched in the frame's lines, which played their samples themselves
	ldi ZL,(1<<OCF1B)
	sts _SFR_MEM_ADDR(TIFR1),ZL
#endif

	;pop r1-r29
	ldi ZL,1
	clr ZH
pop_loop:
	pop r0
	st Z+,r0 ;store value to register file
	cpi ZL,30
	brlo pop_loop	

no_render:

	;check if it's the last hsync pulse and we are 
	;ready for VSYNC
	lds ZL,sync_pulse
	cpi ZL,0
	breq .+2
	rjmp sync_end

;***************************************************
; Process VSYNC stuff
;***************************************************
	
	;push C-call registers
	push r18
	push r19
	push r20
	push r21
	push r22
	push r23
	push r24
	push r25
	push r26
	push r27

	sei ;must enable ints for re-entrant sync pulses
	clr r1

	;set vsync flags
	clr ZL
	sts sync_phase,ZL
	ldi ZL,SYNC_PRE_EQ_PULSES+SYNC_EQ_PULSES+SYNC_POST_EQ_PULSES
	sts sync_pulse,ZL



	;increment the vsync counter
	lds r24,vsync_counter
	lds r25,vsync_counter+1
	adiw r24,1
	sts vsync_counter,r24
	sts vsync_counter+1,r25


	;process user pre callback
	lds ZL,pre_vsync_user_callback+0
	lds ZH,pre_vsync_user_callback+1
	cp  ZL,r1
	cpc ZH,r1
	breq .+2 
	icall

	;refresh buttons states
	#if CONTROLLERS_VSYNC_READ == 1
		call ReadControllers
	#endif 
	
	;invoke stuff the video mode may have to do
	call VideoModeVsync	

	;process music (music, envelopes, etc)
#if SOUND_MIXER != MIXER_TYPE_NULL
	call process_music
#endif
	clr r1

	;process user post callback
	lds ZL,post_vsync_user_callback+0
	lds ZH,post_vsync_user_callback+1
	cp  ZL,r1
	cpc ZH,r1
	breq .+2 
	icall

	#if SNES_MOUSE == 1
		call ReadMouseExtendedData
		call ProcessMouseMovement
	#endif

	pop r27
	pop r26
	pop r25
	pop r24
	pop r23
	pop r22
	pop r21
	pop r20
	pop r19
	pop r18
	
sync_end:	
	;restore flags
	pop ZL
	out _SFR_IO_ADDR(SREG),ZL
	
	pop ZH
	pop ZL
	pop r1
	pop r0
	reti


;*************************************************
; Generate a H-Sync pulse 
; Called by video modes when rendering a frame.
; Note: TCNT1 should be equal to 
; 0x68 on the cbi 
; 0xf0 on the sbi 
;	
; Destroys: ZL (r30)
;*************************************************
hsync_pulse:
	cbi _SFR_IO_ADDR(SYNC_PORT),SYNC_PIN ;2
	ldi ZL,2
	rjmp .
	call update_sound

	lds ZL,sync_pulse
	dec ZL
	sts sync_pulse,ZL

	ret

#if SOUND_STREAM != 0
	.if (STREAM_OCR1B_EQ & 0x80) || !(STREAM_OCR1B_B & 0x80)
	.error "SOUND_STREAM: the two compare B values are told apart by bit 7"
	.endif

;**********************************************************
; A stream's second sample in the blank's hsync lines (compare B at STREAM_OCR1B_B, enabled
; after the vsync while bit 0 of sound_stream is set): mix_pos's next sample, as update_sound
; plays the first. Its slot is left at 0x80, and the read stops at sound_stream_w (the ring
; empty: silence, nothing lost). Bit 0 is only set with bit 7. ZL is pushed.
;**********************************************************
stream_b_isr:
	push  ZH
	in    ZH,      _SFR_IO_ADDR(SREG)
	push  ZH
	push  r16
	push  r17
	lds   ZL,      mix_pos
	lds   ZH,      mix_pos+1
	ld    r16,     Z
	sts   _SFR_MEM_ADDR(OCR2A), r16 ; TCNT1 1037 (if entered at once)
	lds   r16,     sound_stream_w
	lds   r17,     sound_stream_w+1
	cp    ZL,      r16
	cpc   ZH,      r17
	brne  1f
	sts   sound_stream_held, r16    ; (an address in mix_buf: not 0)
	rjmp  2f
1:	ldi   r16,     0x80
	st    Z+,      r16
	ldi   r16,     hi8(mix_buf+MIX_BUF_SIZE)
	cpi   ZL,      lo8(mix_buf+MIX_BUF_SIZE)
	cpc   ZH,      r16
	brlo  3f
	ldi   ZL,      lo8(mix_buf)
	ldi   ZH,      hi8(mix_buf)
3:	sts   mix_pos, ZL
	sts   mix_pos+1, ZH
2:	pop   r17
	pop   r16
	pop   ZH
	out   _SFR_IO_ADDR(SREG), ZH
	pop   ZH
	pop   ZL
	reti

;**********************************************************
; The vsync's half lines without update_sound (pre-eq, EQ, post-eq): 64 cycles with the
; call. A stream's second sample when bit 0 of sound_stream is set (22 cycles from the cbi,
; as update_sound's first in the other half lines; its slot left at 0x80, the read stopped at
; sound_stream_w), and compare B for the EQ pulses. ZL, ZH, r0, r1 and SREG are the
; interrupt's.
;**********************************************************
stream_half:
	push  r16                        ;  0
	push  r17                        ;  2
	lds   r0,      sound_stream      ;  4
	lds   ZL,      mix_pos           ;  6
	lds   ZH,      mix_pos+1         ;  8
	sbrs  r0,      0                 ; 10
	rjmp  2f                         ; 11: off, at 13
	ld    r16,     Z                 ; 12
	sts   _SFR_MEM_ADDR(OCR2A), r16  ; 14 (22 from the cbi)
	lds   r16,     sound_stream_w    ; 16
	lds   r17,     sound_stream_w+1  ; 18
	cp    ZL,      r16               ; 20
	cpc   ZH,      r17               ; 21
	breq  3f                         ; 22: held, at 24
	ldi   r16,     0x80              ; 23
	st    Z+,      r16               ; 24
	ldi   r16,     hi8(mix_buf+MIX_BUF_SIZE) ; 26
	cpi   ZL,      lo8(mix_buf+MIX_BUF_SIZE) ; 27
	cpc   ZH,      r16               ; 28
	brlo  1f                         ; 29: at 31
	ldi   ZL,      lo8(mix_buf)      ; 30
	ldi   ZH,      hi8(mix_buf)      ; 31
	rjmp  6f                         ; 32
1:	rjmp  .                          ; 31
	nop                              ; 33
6:	sts   mix_pos, ZL                ; 34
	sts   mix_pos+1, ZH              ; 36
	rjmp  4f                         ; 38
3:	sts   sound_stream_held, r0      ; 24 (held)
	ldi   r16,     4                 ; 26
	dec   r16
	brne  .-4                        ; 27-37
	rjmp  4f                         ; 38
2:	ldi   r16,     8                 ; 13 (off)
	dec   r16
	brne  .-4                        ; 14-36
	nop                              ; 37
	rjmp  4f                         ; 38
4:	ldi   r16,     hi8(STREAM_OCR1B_EQ) ; 40
	sts   _SFR_MEM_ADDR(OCR1BH), r16 ; 41
	ldi   r16,     lo8(STREAM_OCR1B_EQ) ; 43
	sts   _SFR_MEM_ADDR(OCR1BL), r16 ; 44
	pop   r17                        ; 46
	pop   r16                        ; 48
	ldi   ZL,      2                 ; 50
	dec   ZL
	brne  .-4                        ; 51-55
	ret                              ; 56: 4 + 56 + 4 = 64
#endif


;************************************
; This flag is set on each VSYNC by
; the engine. This func is used to
; synchronize the programs on frame
; rate (60hz).
;
; C-callable
;************************************
.section .text.GetVsyncFlag
GetVsyncFlag:
	lds r24,sync_flags
	andi r24,SYNC_FLAG_VSYNC
	ret

;*****************************
; Clear the VSYNC flag.
; 
; C-callable
;*****************************
.section .text.ClearVsyncFlag
ClearVsyncFlag:
	lds r18,sync_flags
	andi r18,~SYNC_FLAG_VSYNC
	sts sync_flags,r18
	ret


;************************************
; Read the current vsync counter.
; This value is incremented by the kernel
; on each vertical sync (60hz). Can be used
; for timeout functions.
;
; C-callable
; returns: (unsigned int) r25:r24
;************************************
.section .text.GetVsyncCounter
GetVsyncCounter:
	lds r24,vsync_counter
	lds r25,vsync_counter+1
	ret

;************************************
; Clear the vsync counter.
;
; C-callable
;************************************
.section .text.ClearVsyncCounter
ClearVsyncCounter:
	sts vsync_counter,r1
	sts vsync_counter+1,r1
	ret

;************************************
; Set the vsync counter.
;
; C-callable
; r25:r24=(unsigned int)count
;************************************
.section .text.SetVsyncCounter
SetVsyncCounter:
        sts vsync_counter,r24
        sts vsync_counter+1,r25
        ret


;*****************************
; Return joypad 1 or 2 buttons status
; C-callable
; r24=joypad No (0 or 1)
; returns: (int) r25:r24
;*****************************
.section .text.ReadJoypad
ReadJoypad:	
	tst r24
	brne rj_p2
		
	lds r24,joypad1_status_lo
	lds r25,joypad1_status_lo+1
	ret
rj_p2:
	lds r24,joypad2_status_lo
	lds r25,joypad2_status_lo+1	

	ret

;*****************************
; Return joypad 1 or 2 buttons status
; C-callable
; r24=joypad No (0 or 1)
; returns: (int) r25:r24
;*****************************
#if SNES_MOUSE == 1
.section .text.ReadJoypadExt
ReadJoypadExt:

	tst r24
	brne rj_p2m
		
	lds r24,joypad1_status_hi
	lds r25,joypad1_status_hi+1
	ret
rj_p2m:
	lds r24,joypad2_status_hi
	lds r25,joypad2_status_hi+1	
	ret
#endif
	
;*****************************
; Performs a soft-reset
; C-callable
;*****************************
.section .text.SoftReset
SoftReset:

	; First check whether the watchdog is already running, if so, return.
	; This may happen if the soft reset is called from interrupt, which
	; happens if CONTROLLERS_VSYNC_READ is set nonzero.
	; Note that no "wdr" is used, it is unnecessary. If the watchdog
	; resets right when it was enabled, that's all right.
	
	ldi  ZL,       lo8(_SFR_MEM_ADDR(WDTCSR))
	ldi  ZH,       hi8(_SFR_MEM_ADDR(WDTCSR))
	ld   r24,      Z
	sbrc r24,      WDE     ; Watchdog already enabled?
	ret                    ; If so, return doing nothing (let it time out)
	ldi  r24,      (1 << WDCE) | (1 << WDE)
	ldi  r25,      (1 << WDE) ; Enable Watchdog, 16ms timeout
	cli
	st   Z,        r24
	st   Z,        r25
	sei
	rjmp .-2               ; Halt user program
	
;****************************
; Wait for n microseconds
; r25:r24 - us to wait
; returns: void
;****************************
.section .text.WaitUs
WaitUs:	
	ldi r23,8
	dec 23
	brne .-4 ;~1 us
	nop
	sbiw r24,1
	brne WaitUs

	ret
	
;****************************
; Write byte to EEPROM
; extern void WriteEeprom(int addr,u8 value)
; r25:r24 - addr
; r22 - value to write
;****************************

.section .text.WriteEeprom
WriteEeprom:
   ; Wait for completion of previous write
   sbic _SFR_IO_ADDR(EECR),EEPE
   rjmp WriteEeprom
   ; Set up address (r25:r24) in address register
   out _SFR_IO_ADDR(EEARH), r25
   out _SFR_IO_ADDR(EEARL), r24
   ; Write data (r22) to Data Register
   out _SFR_IO_ADDR(EEDR),r22
   cli
   ; Write logical one to EEMPE
   sbi _SFR_IO_ADDR(EECR),EEMPE
   ; Start eeprom write by setting EEPE
   sbi _SFR_IO_ADDR(EECR),EEPE
   sei
   ret


;****************************
; Read byte from EEPROM
; extern unsigned char ReadEeprom(int addr)
; r25:r24 - addr
; r24 - value read
;****************************
.section .text.ReadEeprom
ReadEeprom:
   ; Wait for completion of previous write
   sbic _SFR_IO_ADDR(EECR),EEPE
   rjmp ReadEeprom
   ; Set up address (r25:r24) in address register
   out _SFR_IO_ADDR(EEARH), r25
   out _SFR_IO_ADDR(EEARL), r24
   ; Start eeprom read by writing EERE
   cli
   sbi _SFR_IO_ADDR(EECR),EERE
   ; Read data from Data Register
   in r24,_SFR_IO_ADDR(EEDR)
   sei
   ret



;****************************
; Sets a callback that will be invoked at
; the very beginning of VSYNC, *before* the kernel's
; processing (ie:controllers reading, sound mixing).
; C callable
; r25:r24 - pointer to C function: void ptr*(void)
;****************************
.section .text.SetUserPreVsyncCallback
SetUserPreVsyncCallback:
	sts pre_vsync_user_callback+0,r24
	sts pre_vsync_user_callback+1,r25
	ret


;****************************
; Sets a callback that will be invoked at
; the very beginning of VSYNC, *after* the kernel
; processing.(ie:controllers reading, sound mixing).
; C callable
; r25:r24 - pointer to C function: void ptr*(void)
;****************************
.section .text.SetUserPostVsyncCallback
SetUserPostVsyncCallback:
	sts post_vsync_user_callback+0,r24
	sts post_vsync_user_callback+1,r25
	ret

;****************************
; Return true (1) if the program run on uzem
; C callable
;****************************
.section .text.IsRunningInEmulator
IsRunningInEmulator:
	ldi r26,0xaa
	sts 0xff,r26
	lds r25,0xff
	ldi r24,1
	cpse r25,r26	
	clr r24
	ret


;****************************
; Wait for the specified amount of clocks * 4
; Note this is approximative. 
; C callable
; r25:r24 - clocks to wait
;****************************
.global WaitClocks
.section .text.WaitClocks
WaitClocks:

1:	
	sbiw r24,1
	brne 1b
		
	ret

;****************************
; Turns on the onboard LED on PD4
; C callable
;****************************
.global SetLedOn
.section .text.SetLedOn
SetLedOn:
	sbi _SFR_IO_ADDR(PORTD),PD4
	ret

;****************************
; Turns off the onboard LED on PD4
; C callable
;****************************
.global SetLedOff
.section .text.SetLedOff
SetLedOff:
	cbi _SFR_IO_ADDR(PORTD),PD4
	ret

;****************************
; Toggles the onboard LED on PD4
; C callable
;****************************
.global ToggleLed
.section .text.ToggleLed
ToggleLed:
	sbi _SFR_IO_ADDR(PIND),PD4
	ret

//for internal debug use
.global internal_spi_byte
.section .text.internal_spi_byte
internal_spi_byte:

	out _SFR_IO_ADDR(SPDR),r24
	ldi r25,5
	dec r25
	brne .-4 ;wait 15 cycles
	in r24,_SFR_IO_ADDR(SPSR) ;clear flag
	in r24,_SFR_IO_ADDR(SPDR) ;read next pixel
	ret

;****************************
; Read the AVR MCU fuses
; C callable
;****************************
.global GetFuses
.section .text.GetFuses
GetFuses:
	;read low fuses byte
	clr zl
	clr zh
	in r22,_SFR_IO_ADDR(SPMCSR)
	ori r22,(1 << BLBSET) | (1 << SPMEN)
	cli
	out _SFR_IO_ADDR(SPMCSR),r22
	lpm r22,Z
	sei

	;read hi fuses byte
	ldi zl,3
	clr zh
	in r23,_SFR_IO_ADDR(SPMCSR)
	ori r23,(1 << BLBSET) | (1 << SPMEN)
	cli
	out _SFR_IO_ADDR(SPMCSR),r23
	lpm r23,Z
	sei

	;read extended fuses byte
	ldi zl,2
	clr zh
	in r24,_SFR_IO_ADDR(SPMCSR)
	ori r24,(1 << BLBSET) | (1 << SPMEN)
	cli
	out _SFR_IO_ADDR(SPMCSR),r24
	lpm r24,Z
	sei

	clr r25

	ret

#if TRUE_RANDOM_GEN == 1
	;****************************
	; Generates a true 16-bit random number
	; based upon the watchdog timer RC oscillator
	; entropy. Should not be called by user code because it
	; messes timer1. This function is invoke upon 
	; initialization by wdt_init(void)
	;****************************

	.global wdt_randomize
	.section .text.wdt_randomize
	wdt_randomize:

		;set timer 1 full speed count to 0xffff
		ldi r24,0
		sts sync_pulse,r24


		sts _SFR_MEM_ADDR(TIMSK1),r24
		sts _SFR_MEM_ADDR(OCR1AL),r24
		sts _SFR_MEM_ADDR(OCR1AH),r24
		sts _SFR_MEM_ADDR(OCR1BL),r24
		sts _SFR_MEM_ADDR(OCR1BH),r24
		sts _SFR_MEM_ADDR(TCNT1H),r24
		sts _SFR_MEM_ADDR(TCNT1L),r24
		
		sts _SFR_MEM_ADDR(TCCR1A),r24	
		ldi 24,(1<<CS10)
		sts _SFR_MEM_ADDR(TCCR1B),r24

		cli

		;enable watchdog at fastest speed and generate interrupts
		ldi r24,0
		sts _SFR_MEM_ADDR(MCUSR),r24	
		ldi r25,(1<<WDIE)+(1<<WDE)+(0<<WDP3)+(0<<WDP2)+(0<<WDP1)+(0<<WDP0)
		lds r24,_SFR_MEM_ADDR(WDTCSR)
		ori r24,(1<<WDCE)+(1<<WDE)
		sts _SFR_MEM_ADDR(WDTCSR),r24
		sts _SFR_MEM_ADDR(WDTCSR),r25
	
		sei

		;generate 8 random cycles
	wait:
		lds r24,sync_pulse ;using the yet unalocated "sync_pulse" as a temp variable
		cpi r24,8
		brlo wait

		ret

	;********************************
	; Returns the random seed generated
	; at startup
	; C-Callable
	; Returns: r24:r25(u16)
	;********************************

	.global GetTrueRandomSeed
	.section .text.GetTrueRandomSeed
	GetTrueRandomSeed:
		lds r24,random_value
		lds r25,random_value+1
		ret

	.global WDT_vect
	.section .text.WDT_vect
	;*************************************
	; Watchdog timer interrupt
	;*************************************
	WDT_vect:
		;save flags & status register
		push r16
		push r17

		in r16,_SFR_IO_ADDR(SREG)
		push r16

		lds r16,sync_pulse
		inc r16
		sts sync_pulse,r16

		;XOR succesive timer1 LSB into a int
		sbrc r16,0
		rjmp 1f
		lds r17,random_value
		lds r16,_SFR_MEM_ADDR(TCNT1L)
		eor r17,r16
		sts random_value,r17
		rjmp 2f
	1:
		lds r17,random_value+1
		lds r16,_SFR_MEM_ADDR(TCNT1L)
		eor r17,r16
		sts random_value+1,r17
	2:

		ldi r16,(1<<WDIE)+(1<<WDE)
		sts _SFR_MEM_ADDR(WDTCSR),r16

		;restore flags
		pop r16
		out _SFR_IO_ADDR(SREG),r16
	
		pop r17
		pop r16
		reti
#endif
