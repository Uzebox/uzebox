/*
 *  Uzebox(tm) Global defines and build options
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

/** 
 * ==============================================================================
 *
 * This file contains default compilation setting that sets the video mode and 
 * enables certains options. Note that these options affects the
 * memory consomption (RAM & FLASH).
 *
 * ===============================================================================
 */
#ifndef __DEFINES_H_
	#define __DEFINES_H_
 	#include <avr/io.h>

	//Used by custom video modes to add quotes to paths
	#define Q(x) #x
	#define QUOTE(x) Q(x)

	//For some reason the Atmega1284P io.h does not include the old "PA0" defines
	#ifndef PA0
		#define PA0 PORTA0
		#define PA1 PORTA1 
		#define PA2 PORTA2 
		#define PA3 PORTA3 
		#define PA4 PORTA4 
		#define PA5 PORTA5 
		#define PA6 PORTA6 
		#define PA7 PORTA7 
	#endif
	#ifndef PB0
		#define PB0 PORTB0
		#define PB1 PORTB1 
		#define PB2 PORTB2 
		#define PB3 PORTB3 
		#define PB4 PORTB4 
		#define PB5 PORTB5 
		#define PB6 PORTB6 
		#define PB7 PORTB7 
	#endif
	#ifndef PC0
		#define PC0 PORTC0
		#define PC1 PORTC1 
		#define PC2 PORTC2 
		#define PC3 PORTC3 
		#define PC4 PORTC4 
		#define PC5 PORTC5 
		#define PC6 PORTC6 
		#define PC7 PORTC7 
	#endif
	#ifndef PD0
		#define PD0 PORTD0
		#define PD1 PORTD1 
		#define PD2 PORTD2 
		#define PD3 PORTD3 
		#define PD4 PORTD4 
		#define PD5 PORTD5 
		#define PD6 PORTD6 
		#define PD7 PORTD7 
	#endif


	//Generic define
	#define DISABLED 0
	#define ENABLED  1
	
	#define MIXER_TYPE_VSYNC 	0
	#define MIXER_TYPE_INLINE	1
	#define MIXER_TYPE_CUSTOM	2
	#define MIXER_TYPE_NULL		3

	#define MIDI	0
	#define MOD	1
	#define STREAM	2


 	/*
	 * Defines the video mode to use. 
	 *
	 * 0 = Reserved
	 * 1 = 40x28 Tile-only. 'Unlimited' tiles per frame (16 bit VRAM). 6x8 tiles.
	 * 2 = 22x26 Tiles+Sprites, full-screen scrolling with split screens. Max 256 background tiles. 6x8 tiles & sprites.
	 * 3 = 30x28 Tiles+Sprites (currently no scrolling). Max 256 background tiles. 8x8 tiles. 
	 */	
	#ifndef VIDEO_MODE 
		#define VIDEO_MODE 1
	#endif

	/*
	 * Enable horizontal scrolling for video mode 2.
	 * 
	 * Note: This option needs 9K of flash due to unrolled loops.
	 * 
	 * 0 = no
	 * 1 = yes
	 */	
	#ifndef MODE2_HORIZONTAL_SCROLLING
		#define MODE2_HORIZONTAL_SCROLLING 1
	#endif


	/*
	 * Display the Uzebox logo when the console is reset
	 * 0 = none
	 * 1 = with "bling" sound
	 * 2 = with "uzebox" synth voice (PCM required, MIXER_CHAN4_TYPE must == 1)
	 */
	#ifndef INTRO_LOGO
		#define INTRO_LOGO 1
	#endif

	/*
	 * Wave table for the intro when using the "bling" sound (INTRO_LOGO == 1)
	 * The default value corresponds to the default wavetables (see MIXER_WAVES)
	 * You should set this if you use a custom wavetable with the intro
	 * logo enabled.
	 */
	#ifndef INTRO_WAVETABLE
		#define INTRO_WAVETABLE 8
	#endif

	/*
	 * Joystick type used on the board.
	 * Note: Will be read from EEPROM in a future release. 
	 *
	 * 0 = SNES
	 * 1 = NES
	 */
	#ifndef JOYSTICK
		#define JOYSTICK 0
	#endif

	/*
	 * Adds support to generate a true random seed upon
	 * startup. This uses the watchdog timer RC oscillator
	 * entropy to generate a non-deterministic seed that can
	 * be used in rand().
	 *
	 * 0 = no support
	 * 1 = support enabled
	 */
	#ifndef TRUE_RANDOM_GEN
		#define TRUE_RANDOM_GEN 0
	#endif

	/*
	 * Adds support  code for the SNES mouse.
	 *
	 * 0 = no support
	 * 1 = support enabled
	 */
	#ifndef SNES_MOUSE
		#define SNES_MOUSE 0
	#endif
	
	/*
	 * Activates the MIDI-IN support. 
	 * Not supported with video mode 2.
	 *
	 * 0 = no
	 * 1 = yes
	 */
	#ifndef MIDI_IN
		#define MIDI_IN 0
	#elif MIDI_IN == 1
		#define UART 1
	#endif

	/*
	 * Activates the UART receive and transmit ring buffers
	 * Not supported with video mode 2.
	 *
	 * 0 = no
	 * 1 = yes
	 */
	#ifndef UART
		#define UART 0
	#endif

	/*
	 * Define the UART receive buffer size. Must be a power of 2.
	 * Not supported with video mode 2.
	 *
	 * 0 = no
	 * 1 = yes
	 */
	#ifndef UART_RX_BUFFER_SIZE
		#define UART_RX_BUFFER_SIZE 0
	#else
		#if UART_RX_BUFFER_SIZE % 2 != 0
			#error Invalid size for UART_RX_BUFFER_SIZE: must be a power of 2.
		#endif
	#endif

	/*
	 * Define the UART transmit buffer size. Must be a power of 2.
	 * Not supported with video mode 2.
	 *
	 * 0 = no
	 * 1 = yes
	 */
	#ifndef UART_TX_BUFFER_SIZE
		#define UART_TX_BUFFER_SIZE 0
	#else
		#if UART_TX_BUFFER_SIZE % 2 != 0
			#error Invalid size for UART_TX_BUFFER_SIZE: must be a power of 2.
		#endif
	#endif

	/*
	 * Screen center adjustment for mode 1 only.
	 * Useful if your game field absolutely needs a non-even width.
	 * Do not go more than +14/-14 (video mode dependent).
	 *
	 * Center = 0
	 */
	#ifndef CENTER_ADJUSTMENT
		#define CENTER_ADJUSTMENT 0
	#endif

	/*
	 * Channel 4 type
	 *
	 * 0=LFSR noise
	 * 1=PCM
	 */
	#ifndef MIXER_CHAN4_TYPE
		#define MIXER_CHAN4_TYPE 0
	#endif


	/*
	 * Define wavetable
	 *
	 * Specify the location of the wave table
	 */
	#ifndef MIXER_WAVES
		#define MIXER_WAVES "data/sounds.inc"
	#endif


	/*
	 * Include default mixer waves (takes ~2.5K of flash)
	 */
	#ifndef INCLUDE_DEFAULT_WAVES
		#define INCLUDE_DEFAULT_WAVES 1
	#endif

	/*
	 * Disable 1 or more sound channels mixing to 
	 * regain CPU cycles. 
	 *
	 * Sound channel 1 is always enabled. 	 
	 *
	 * 0=disable
	 * 1=enable
	 */
	
	//Applies only with the Vsync audio mixer.
	#ifndef SOUND_CHANNEL_2_ENABLE
		#define SOUND_CHANNEL_2_ENABLE 1
	#endif
	//Applies only with the Vsync audio mixer.
	#ifndef SOUND_CHANNEL_3_ENABLE
		#define SOUND_CHANNEL_3_ENABLE 1
	#endif
	//Applies only with the Vsync audio mixer.
	#ifndef SOUND_CHANNEL_4_ENABLE
		#define SOUND_CHANNEL_4_ENABLE 1
	#endif
	//Applies only with the inline audio mixer.
	#ifndef SOUND_CHANNEL_5_ENABLE
		#define SOUND_CHANNEL_5_ENABLE 1
	#endif

	/*
	 * Completely remove all the sound mixer & repalyer code.
	 * The ring buffer (vsync mixer only) & basic sound functionality is preserved for 
	 * the emulator and application that fills themselves the buffer.
	 */
	#ifndef ENABLE_MIXER
		#define ENABLE_MIXER 1
	#endif

	/*
	 * Define the ammount of memory to allocate
	 * for ramtiles 
	 * (used in video modes that supports ramtiles)
	 */
	 
	#ifndef RAM_TILES_COUNT
		#define RAM_TILES_COUNT 0
	#endif

	/*
	 * Defines the numbers of sprites to alloacate ressources for.
	 * (used in video modes that supports sprites)
	 */
	#ifndef MAX_SPRITES
		#define MAX_SPRITES 32
	#endif

	/*
	 * Number of screen sections to allocate memory for
	 * Min=1, Max=SCREEN_TILES_V*TILE_HEIGHT
	 * (used in video modes that supports screen sections)
	 */
	#ifndef SCREEN_SECTIONS_COUNT
		#define SCREEN_SECTIONS_COUNT 1
	#endif

	/*
	 * Determines who reads the controllers (joypad and mouse)
	 * 1 = The kernel reads the controllers during VSYNC (default)
	 * 0= The user program will control when to read the controller by using ReadControllers();
	 */
	#ifndef CONTROLLERS_VSYNC_READ
		#define CONTROLLERS_VSYNC_READ 1
	#endif

	/*
	 * Determines the audio backend to use:
	 * 
	 * MIXER_TYPE_VSYNC  (0)	Mixes 262 samples during each VSYNC. Requires a 524 RAM buffer. (Default)
	 * MIXER_TYPE_CUSTOM (2)	Application-owned backend, storage and initialization.
	 * MIXER_TYPE_NULL   (3)	Video sync timing only: no audio state, PWM or music.
	 *                       Requires INTRO_LOGO=0; does not poll the UART.
	 * MIXER_TYPE_INLINE (1)	Mixes 1 sample each HSYNC. Does not require a RAM buffer. 
	 *							Note: Video modes 2 and 3 with scrolling don't have enough free cycles
	 *						    during HBLANK to use this mixer. 
	 */
	#ifndef SOUND_MIXER
		#define SOUND_MIXER MIXER_TYPE_VSYNC
	#endif

	/* MIXER_TYPE_CUSTOM includes an application-owned assembly backend instead
	 * of a stock mixer. It owns all storage and exports InitCustomMixer
	 * (C ABI, called with interrupts disabled), sound_enabled, process_music,
	 * update_sound, and any audio entry points used by the selected video mode.
	 * It must preserve the kernel sync/register ABI (including phase-specific
	 * VSYNC pulse timing) and declare its actual AUDIO_OUT_HSYNC_CYCLES for
	 * scanline scheduling. No stock PCM buffer is declared, allocated or
	 * initialized on this path.
	 */
	#ifndef CUSTOM_MIXER_FILE
		#define CUSTOM_MIXER_FILE "soundMixerCustom.s"
	#endif

	/* Remove the stock synth/music state and API. The VSYNC backend still
	 * owns its normal PCM buffer; a custom backend owns its own storage.
	 * ENABLE_MIXER=0 alone retains the legacy stock channel ABI.
	 * Set INTRO_LOGO=0 when removing the stock music engine.
	 * The null backend requires NO_CHANNELS=1. Custom backends default to 1;
	 * override a custom backend with NO_CHANNELS=0
	 * only if the backend implements the stock channel ABI.
	 */
	#ifndef NO_CHANNELS
		#if SOUND_MIXER == MIXER_TYPE_CUSTOM || SOUND_MIXER == MIXER_TYPE_NULL
			#define NO_CHANNELS 1
		#else
			#define NO_CHANNELS 0
		#endif
	#endif

	/*
	 * SOUND_STREAM=1: the program can play a stream from mix_buf, read at mix_pos, at
	 * 31,468 Hz (two samples a line) as well as 15,734 (demos/Uzeamp/plan-stream.md).
	 * sound_stream (u8): bit 0, each line's second sample, mix_pos's next, is played half a
	 * line after the first: in the vsync's other half lines, and by Timer1's compare B in
	 * the hsync lines of the blank (STREAM_OCR1B_B, enabled after each vsync; its vector
	 * serves the vsync's EQ pulses too, their compare 4 cycles earlier for the dispatch).
	 * Bit 7, a stream: every sample played leaves 0x80 in its slot, and the read stops at
	 * sound_stream_w (u16), the next slot the stream fills: an empty ring plays silence and
	 * loses nothing (sound_stream_held is then set). Bit 0 only with bit 7. A video mode's
	 * frame plays its lines' samples itself, the same way. update_sound keeps its cycles.
	 * Off: every other game builds the kernel as it was.
	 */
	#ifndef SOUND_STREAM
		#define SOUND_STREAM 0
	#endif
	#if SOUND_STREAM != 0 && SOUND_MIXER != MIXER_TYPE_VSYNC
		#error SOUND_STREAM needs the vsync mixer (SOUND_MIXER=0): the stream is in mix_buf
	#endif
	#define STREAM_OCR1B_EQ (0x31D - 4)  /* the EQ pulses' compare B: bit 7 clear */
	#define STREAM_OCR1B_B  1010         /* the second sample's: bit 7 set; it writes OCR2A at
	                                     ** TCNT1 1037, 910 after the first (TCNT1 127) */


	#ifndef MUSIC_ENGINE
		#define MUSIC_ENGINE MIDI
	#endif


	#if MUSIC_ENGINE == STREAM
		#ifndef SONG_BUFFER_MIN
			#define SONG_BUFFER_MIN	2
		#endif
	#endif

	/*
	 * Kernel Internal settings, do not modify
	 */

	//Pin used to enable the AD723
	#define VIDEOCE_PIN PB4

	//sound player master volume
	#define DEFAULT_MASTER_VOL	0x6f

	//Joypad standard buttons mappings.
	//Applies to both NES & SNES gamepads.
	#define TYPE_SNES	0
	#define TYPE_NES	1

	#if JOYSTICK == TYPE_SNES
		#define BTN_SR		2048
		#define BTN_SL		1024
		#define BTN_X		512
		#define BTN_A		256
		#define BTN_RIGHT	128
		#define BTN_LEFT	64
		#define BTN_DOWN	32
		#define BTN_UP		16
		#define BTN_START	8
		#define BTN_SELECT	4
		#define BTN_Y		2
		#define BTN_B		1
	#elif JOYSTICK == TYPE_NES
		#define BTN_SR		2048 //unused
		#define BTN_SL		1024 //unused
		#define BTN_X		512 //unused
		#define BTN_Y		256 //unused

		#define BTN_RIGHT	128
		#define BTN_LEFT	64
		#define BTN_DOWN	32
		#define BTN_UP		16
		#define BTN_START	8
		#define BTN_SELECT	4
		#define BTN_B		2
		#define BTN_A		1
	#endif

	#define BTN_MOUSE_LEFT	512
	#define BTN_MOUSE_RIGHT	256
	#define MOUSE_SIGNATURE	32768

	#define MOUSE_SENSITIVITY_LOW		0b00//Hyperkin only support hardware sensitivity(button)
	#define MOUSE_SENSITIVITY_MEDIUM	0b10//probably these should not be used for compatibility
	#define MOUSE_SENSITIVITY_HIGH		0b01

	#define LIGHTGUN_TRIGGER	12
	#define LIGHTGUN_SENSE		13

	
	//Screen sections flags
	#define SCT_PRIORITY_BG  0
	#define SCT_PRIORITY_SPR 1

	//Sprites Options
	#define SPR_OVERFLOW_CLIP   0
	#define SPR_OVERFLOW_ROTATE 1
	#define SPR_FLIP_X 1
	#define SPR_FLIP_Y 2


	//Patch commands
	#define PC_ENV_SPEED	 0
	#define PC_NOISE_PARAMS	 1
	#define PC_WAVE			 2
	#define PC_NOTE_UP		 3
	#define PC_NOTE_DOWN	 4
	#define PC_NOTE_CUT		 5
	#define PC_NOTE_HOLD 	 6
	#define PC_ENV_VOL		 7
	#define PC_PITCH		 8
	#define PC_TREMOLO_LEVEL 9
	#define PC_TREMOLO_RATE	10
	#define PC_SLIDE		11
	#define PC_SLIDE_SPEED	12
	#define PC_LOOP_START	13
	#define PC_LOOP_END		14
	#define PATCH_END		0xff


	#if SOUND_MIXER == MIXER_TYPE_NULL && NO_CHANNELS == 0
		#error MIXER_TYPE_NULL requires NO_CHANNELS=1.
	#endif

	#if NO_CHANNELS && INTRO_LOGO != 0
		#error NO_CHANNELS requires INTRO_LOGO=0; the built-in intro uses the stock music engine.
	#endif

	#if NO_CHANNELS && SOUND_MIXER == MIXER_TYPE_INLINE
		#error NO_CHANNELS requires the VSYNC PCM output path or an application-supplied mixer.
	#endif

	#if SOUND_MIXER == MIXER_TYPE_INLINE
		#define WAVE_CHANNELS		3
		#define NOISE_CHANNELS		1
		#define MIXER_CHAN4_TYPE	0
		#define CHANNEL_STRUCT_SIZE	6

		#if (SOUND_CHANNEL_5_ENABLE > 0)
			#define PCM_CHANNELS 1
			#define CHANNELS WAVE_CHANNELS+NOISE_CHANNELS+PCM_CHANNELS
			
			#if UART == 1
				#define AUDIO_OUT_HSYNC_CYCLES (232)
				#define AUDIO_OUT_VSYNC_CYCLES (232)
			#elif UART == 2
				#define AUDIO_OUT_HSYNC_CYCLES (217)
				#define AUDIO_OUT_VSYNC_CYCLES (217)
			#else
				#define AUDIO_OUT_HSYNC_CYCLES (189)
				#define AUDIO_OUT_VSYNC_CYCLES (189)
			#endif 
		#else
			#define PCM_CHANNELS 0
			#define CHANNELS WAVE_CHANNELS+NOISE_CHANNELS
			
			#if UART == 1
				#define AUDIO_OUT_HSYNC_CYCLES (187)
				#define AUDIO_OUT_VSYNC_CYCLES (187)
			#elif UART == 2
				#define AUDIO_OUT_HSYNC_CYCLES (172)
				#define AUDIO_OUT_VSYNC_CYCLES (172)
			#else
				#define AUDIO_OUT_HSYNC_CYCLES (144)
				#define AUDIO_OUT_VSYNC_CYCLES (144)
			#endif
		#endif
	#else

		#if (NO_CHANNELS == 0)
		#if MIXER_CHAN4_TYPE == 0
			#define WAVE_CHANNELS 3
			#define NOISE_CHANNELS 1
			#define PCM_CHANNELS 0		
		#else
			#define WAVE_CHANNELS 3
			#define NOISE_CHANNELS 0
			#define PCM_CHANNELS 1
		#endif
		
		#define CHANNELS WAVE_CHANNELS+NOISE_CHANNELS+PCM_CHANNELS
		#define CHANNEL_STRUCT_SIZE 6
		#else
			#define WAVE_CHANNELS 0
			#define NOISE_CHANNELS 0
			#define PCM_CHANNELS 0
			#define CHANNELS 0
			#define CHANNEL_STRUCT_SIZE 0
		#endif

		#if SOUND_MIXER == MIXER_TYPE_CUSTOM
			#ifndef AUDIO_OUT_HSYNC_CYCLES
				#error MIXER_TYPE_CUSTOM requires AUDIO_OUT_HSYNC_CYCLES.
			#endif
		#elif SOUND_MIXER == MIXER_TYPE_VSYNC || SOUND_MIXER == MIXER_TYPE_NULL
			#define AUDIO_OUT_HSYNC_CYCLES 135
			#define AUDIO_OUT_VSYNC_CYCLES 68
		#else
			#error Invalid SOUND_MIXER type.
		#endif

	#endif

	#define SWEEP_UP   0x80
	#define SWEEP_DOWN 0x00


	//Line rate timer delay: 15.73426 kHz*2 = 1820/2 = 910
	//2x is to account for vsync equalization & serration pulse that are at 2x line rate
	#define HDRIVE_CL 1819
	#define HDRIVE_CL_TWICE 909
	#define SYNC_HSYNC_PULSES 253

	// Used to identify Timer1 value displacement relative to original
	// kernel. Use to restore Timer1 in video modes which use it for their
	// video frame code (scanline termination with Timer1 overflow), so
	// they remain compatible with different kernel versions. Subtract it
	// from the value you are normally programming Timer1 when restoring.
	// See frame_end: in Mode 13's videoMode13core.s as example.
	#define TIMER1_DISPLACE 57

	#define SYNC_PRE_EQ_PULSES 6
	#define SYNC_EQ_PULSES 6
	#define SYNC_POST_EQ_PULSES 6

	#define SYNC_FLAG_VSYNC			1
	#define SYNC_FLAG_FIELD			2

	#define SYNC_PIN PB0
	#define SYNC_PORT PORTB
	#define DATA_PORT PORTC

	#define VIDEO_PORT _SFR_IO_ADDR(DATA_PORT)

	#define MIX_BANK_SIZE (SYNC_HSYNC_PULSES + ((SYNC_PRE_EQ_PULSES+SYNC_EQ_PULSES+SYNC_POST_EQ_PULSES)/2))
	#define MIX_BUF_SIZE MIX_BANK_SIZE*2
	//#define MIDI_RX_BUF_SIZE 128

	#define JOYPAD_OUT_PORT PORTA
	#define JOYPAD_IN_PORT PINA
	#define JOYPAD_CLOCK_PIN PA3
	#define JOYPAD_LATCH_PIN PA2
	#define JOYPAD_DATA1_PIN PA0
	#define JOYPAD_DATA2_PIN PA1

	#define EEPROM_BLOCK_SIZE 32
	#define EEPROM_MAX_BLOCKS 64 //(2048/EEPROM_BLOCK_SIZE)
	#define EEPROM_HEADER_SIZE 1
	#define EEPROM_SIGNATURE 0x555A
	#define EEPROM_SIGNATURE2 0x555B
	#define EEPROM_FREE_BLOCK 0xffff
	#define EEPROM_OK 0x0
	#define EEPROM_ERROR_INVALID_BLOCK 0x1
	#define EEPROM_ERROR_FULL 0x2
	#define EEPROM_ERROR_BLOCK_NOT_FOUND 0x3
	#define EEPROM_ERROR_NOT_FORMATTED 0x4

	#if VIDEO_MODE == 1 
		#include "videoMode1/videoMode1.def.h"
	#elif VIDEO_MODE == 2
		#include "videoMode2/videoMode2.def.h"
	#elif VIDEO_MODE == 3
		#include "videoMode3/videoMode3.def.h"
	#elif VIDEO_MODE == 4
		#include "videoMode4/videoMode4.def.h"
	#elif VIDEO_MODE == 5
		#include "videoMode5/videoMode5.def.h"
	#elif VIDEO_MODE == 6
		#include "videoMode6/videoMode6.def.h"
	#elif VIDEO_MODE == 7
		#include "videoMode7/videoMode7.def.h"
	#elif VIDEO_MODE == 8
		#include "videoMode8/videoMode8.def.h"
	#elif VIDEO_MODE == 9
		#include "videoMode9/videoMode9.def.h"
	#elif VIDEO_MODE == 10
		#include "videoMode10/videoMode10.def.h"
	#elif VIDEO_MODE == 12
		#include "videoMode12/videoMode12.def.h"
	#elif VIDEO_MODE == 13
		#include "videoMode13/videoMode13.def.h"
	#elif VIDEO_MODE == 14
		#include "videoMode14/videoMode14.def.h"
	#elif VIDEO_MODE == 23
		#include "videoMode23/videoMode23.def.h"
	#elif VIDEO_MODE == 40
		#include "videoMode40/videoMode40.def.h"
	#elif VIDEO_MODE == 41
		#include "videoMode41/videoMode41.def.h"
	#elif VIDEO_MODE == 42
		#include "videoMode42/videoMode42.def.h"
	#elif VIDEO_MODE == 74
		#include "videoMode74/videoMode74.def.h"
	#elif VIDEO_MODE == 80
		#include "videoMode80/videoMode80.def.h"
	#elif VIDEO_MODE == 90
		#include "videoMode90/videoMode90.def.h"
	#elif VIDEO_MODE == 92
		#include "videoMode92/videoMode92.def.h"
	#elif VIDEO_MODE == 748
		#include "videoMode748/videoMode74.def.h"
	#elif VIDEO_MODE == 0
		//custom user defined video mode
		#include QUOTE(VIDEO_MODE_PATH/videoMode.def.h) 
	#else
		#error Invalid video mode defined with VIDEO_MODE
	#endif

	#ifdef HSYNC_USABLE_CYCLES 
		#if HSYNC_USABLE_CYCLES - AUDIO_OUT_HSYNC_CYCLES <0
			#error There is not enough CPU cycles to support the build options. Try half-duplex UART(-DUART=2), else disable one of: UART(-DUART=0), or audio channel 5(-DSOUND_CHANNEL_5_ENABLE=0), or the inline mixer(-DSOUND_MIXER=0).
		#endif 
	#endif

#endif
