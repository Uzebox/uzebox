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
 * No audio storage, sample I/O, music hook or UART polling. The video core
 * delegates sync-high edges to update_sound, so retain only those timings.
 * ZL bits: 0 = pre/post-EQ, 1 = HSYNC, neither = no sync-high edge.
 * Preserves ZL and all registers except ZH and flags, matching the stock ABI.
 * Sync-high completes at cycle 62 (EQ) or 129 (HSYNC); RET at 68 or 135.
 * Cycle counts exclude the caller's CALL, just like the stock VSYNC backend.
 */

#include <avr/io.h>
#include <defines.h>

.global update_sound
.section .text
update_sound:
	ldi ZH,19
1:	dec ZH
	brne 1b
	rjmp .
	sbrc ZL,0
	sbi _SFR_IO_ADDR(SYNC_PORT),SYNC_PIN
	sbrs ZL,0
	rjmp 2f
	ret
2:
	ldi ZH,20
3:	dec ZH
	brne 3b
	rjmp .
	sbrc ZL,1
	sbi _SFR_IO_ADDR(SYNC_PORT),SYNC_PIN
	sbrs ZL,1
	rjmp .
	ret
