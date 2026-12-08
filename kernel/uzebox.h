/*
 *  Uzebox Kernel functions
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

#ifndef __UZEBOX_H_
#define __UZEBOX_H_

	#include <stdbool.h>
	#include "defines.h"
	#include "kernel.h"
	
	//Include functions & var specific to the video mode used
	#ifdef VMODE_C_PROTOTYPES
		#include VMODE_C_PROTOTYPES
	#endif

	/*
	 * Video Engine structures & functions
	 */
	extern void FadeIn(unsigned char speed,bool blocking);
	extern void FadeOut(unsigned char speed,bool blocking);
	extern void SetSpritesOptions(unsigned char params);
	extern void SetSpritesTileTable(const char *data);

	/**
	 * Toggles the processing of sprites.
	 *
	 * @param visible	When true, sprites are displayed. When set to false, sprites are turned off.
	 * 					Depending on the video mode, a varying number of cpu cycles normally used
	 * 					for processing are freed.
	 */
	extern void SetSpriteVisibility(bool visible);
	extern void MapSprite(unsigned char startSprite,const char *map);
	extern void MapSprite2(unsigned char startSprite,const char *map,u8 spriteFlags);
	extern void MoveSprite(unsigned char startSprite,unsigned char x,unsigned char y,unsigned char width,unsigned char height);
	extern void Scroll(char sx,char sy);

	/**
	 * Fills the entire VRAM with tile #0.
	 *
	 * Before calling this function, you must invoke SetTileTable() to specify the tile set to use.
	 */
	extern void ClearVram(void);
	extern void SetTile(char x,char y, unsigned int tileId);
	extern void SetFont(char x,char y, unsigned char tileId);
	extern void SetFontTilesIndex(unsigned char index);
	extern void SetFontTable(const char *data);
	extern void SetTileTable(const char *data);
	extern void DrawMap(unsigned char x,unsigned char y,const VRAM_PTR_TYPE *map);
	extern void DrawMapRLE(unsigned char x,unsigned char y,const VRAM_PTR_TYPE *map);
	extern void Print(int x,int y,const char *string);
	extern void PrintRam(int x,int y,unsigned char *string);
	extern void PrintBinaryByte(char x,char y,unsigned char byte);
	extern void PrintHexByte(char x,char y,unsigned char byte);
	extern void PrintHexInt(char x,char y,int byte);
	extern void PrintHexLong(char x,char y, uint32_t value);
	extern void PrintLong(int x,int y, unsigned long val);
	extern void PrintByte(int x,int y, unsigned char val,bool zeropad);
	extern void PrintChar(int x,int y,char c);
	extern void PrintInt(int x,int y, unsigned int,bool zeropad);

	extern void Fill(int x,int y,int width,int height,int tile);
	extern void FontFill(int x,int y,int width,int height,int tile);

	extern void WaitVsync(int count);
	extern void ClearVsyncFlag(void);
	extern   u8 GetVsyncFlag(void);
	extern void ClearVsyncCounter();
	extern u16	GetVsyncCounter();
        extern void SetVsyncCounter(u16 count);

	extern void SetRenderingParameters(u8 firstScanlineToRender, u8 verticalTilesToRender);


	/*
	 * Sound Engine functions
	 */	
	#if (NO_CHANNELS == 0)
	extern void SetMasterVolume(unsigned char vol);		//global player volume
	extern   u8 GetMasterVolume();
	extern void TriggerNote(unsigned char channel,unsigned char patch,unsigned char note,unsigned char volume);
	extern void TriggerFx(unsigned char patch,unsigned char volume, bool retrig); //uses a simple voice stealing algorithm
	extern void StopSong();
	#if MUSIC_ENGINE == MIDI
		extern void StartSong(const char *midiSong);
	#elif MUSIC_ENGINE == STREAM
		#if STREAM_MUSIC_RAM
			extern void StartSong();
			extern u8 SongBufBytes();
			extern u8 SongBufFull();
			extern u8 SongBufRead();
			extern void SongBufWrite(u8 t);
			#ifndef SONG_BUF_MIN
				#define SONG_BUFFER_MIN 2
			#endif
		#else//bufferless "streaming"/compressed player
			extern void StartSong(const char *song);
			extern u8 SongBufRead();
		#endif
	#else//MOD
		extern void StartSong(const char *song, u16 startPos, bool loop);
	#endif
	extern void ResumeSong();
	extern void InitMusicPlayer(const struct PatchStruct *patchPointersParam);
	extern void SetSongSpeed(u8 speed);
	extern	 u8 GetSongSpeed();
	extern bool IsSongPlaying();
	#endif // NO_CHANNELS == 0
	#if SOUND_MIXER == MIXER_TYPE_CUSTOM
	extern void InitCustomMixer(void);
	#endif
	extern void EnableSoundEngine();
	extern void DisableSoundEngine();

	#ifndef NO_PC_TREMOLO
		#define	NO_PC_TREMOLO	0
	#endif
	#ifndef NO_PC_SLIDE
		#define NO_PC_SLIDE	0
	#endif
	#ifndef NO_PC_LOOP
		#define NO_PC_LOOP	0
	#endif
	#ifndef NO_CHAN_EXPRESSION
		#define NO_CHAN_EXPRESSION	0
	#endif

	/*
	 * Controllers functions
	 */
	#define BUTTON_UP 0
	#define BUTTON_DOWN 1
	#define BUTTON_CLICK 2
	#define BUTTON_DBLCLICK 3

	extern unsigned int ReadJoypad(unsigned char joypadNo);
	extern unsigned int ReadJoypadExt(unsigned char joypadNo); //use with SNES mouse
	extern char EnableSnesMouse(unsigned char spriteIndex,const char *spriteMap);
	extern bool SetMouseSensitivity(unsigned char value);
	extern unsigned char GetMouseSensitivity();
	extern unsigned char GetMouseX();	
	extern unsigned char GetMouseY();
	extern unsigned int GetActionButton();
	extern unsigned char DetectControllers();
	void ReadControllers(); //use only if CONTROLLERS_VSYNC_READ=0


	/*
	 * EEPROM functions
	 */
    extern void WriteEeprom(unsigned int addr,unsigned char value);
    extern unsigned char ReadEeprom(unsigned int addr);
	extern char EepromWriteBlock(struct EepromBlockStruct *block);
	extern char EepromReadBlock(unsigned int blockId,struct EepromBlockStruct *block);
	extern char EepromBlockExists(unsigned int blockId, u16* eepromAddr, u8* nextFreeBlockId);
	extern bool isEepromFormatted();
	extern void FormatEeprom(void);
	extern void FormatEeprom2(u16 *ids, u8 count);


	/*
	 * UART
	 */	
	extern void UartGoBack(unsigned char count);
	extern u8 UartUnreadCount();
	extern s16 UartReadChar();
	extern s8 UartSendChar(u8 data);		
	extern bool IsUartRxBufferEmpty();
	extern bool IsUartTxBufferEmpty();
	extern bool IsUartTxBufferFull();
	extern void InitUartTxBuffer();
	extern void InitUartRxBuffer();
	extern void UartPutInRxBuffer(u8 ch);

	/*
	 * Misc functions
	 */
	extern void WaitClocks(u16 clocks);
	extern void WaitUs(unsigned int microseconds);
	extern void SoftReset(void);
	extern bool IsRunningInEmulator(void);
	extern bool IsPowerSwitchPressed();

	extern void SetUserPreVsyncCallback(VsyncCallBackFunc);
	extern void SetUserPostVsyncCallback(VsyncCallBackFunc);

	extern void SetLedOn();
	extern void SetLedOff();
	extern void ToggleLed();

	extern u16  GetTrueRandomSeed(); 		//uses the entropy generator to generate a seed. Needs -DTRUE_RANDOM_GEN == 1	
	extern u16 GetPrngNumber(u16);			//non-zero values seeds the LFSR generator (pseudo-random generator)
	
	extern u32 GetFuses();					//read the fuses in the format (MSB) Extended:High:Low (LSB)

	//Debug
	extern void debug_clear();
	extern void debug_char(char c);
	extern void debug_hex(char c);
	extern void debug_str_p(const char* data);
	extern void debug_str_r(char* data,u8 size,bool hex);
	extern void debug_byte(unsigned char val);
	extern void debug_int(u16 i);
	extern void debug_long_hex(u32 i);
	extern void debug_long(unsigned long val);
	extern void debug_crlf();

	// Used to output debugging data in the CUzebox HUD.
	// Example usage:
	//	*debug_port1 = array[0].item1;
	//	*debug_port2 = 42;
	extern u8 volatile * const debug_port1; //= (unsigned char *) 0x39;
	extern u8 volatile * const debug_port2; //= (unsigned char *) 0x3A;

	// Emulator hints and loading-speed requests.
	#define EMU_HINT_INTERLACE 0x01U
	#define EMU_HINT_WEAVE 0x02U
	#define EMU_HINT_AREA_WEIGHTED 0x04U
	#define EMU_HINT_SPI_RAM 0x80U
	#define EMU_HINT_ESP8266 0x81U
	#define EMU_HINT_SPEED 0x82U
	#define EMU_HINT_SD_TIMING 0x83U
	#define EMU_HINT_UZELINK 0x84U
	#define EMU_HINT_ESP8266_AP 0x85U
	#define EMULATOR_HINT_WORD(command, value) \
		((command) == EMU_HINT_SPEED ? (value) : ((command) | ((value) << 8)))
	#define EMULATOR_HINT_MARKER(command, value) do{ \
		__asm__ __volatile__("rjmp 1f\n\t.word 0x4355, %0, %1, %2\n1:" \
		: : "n" ((command) == EMU_HINT_SPEED ? 0x4558U : 0x4848U), \
				"n" (EMULATOR_HINT_WORD((command), (value))), \
				"n" (EMULATOR_HINT_WORD((command), (value)) ^ 0xffffU) : "memory"); \
	}while(0)
	// Constant arguments: SPI RAM takes 64 KiB banks, SD timing takes 0..3, and all other options take 0/1
	#define EmulatorHint(option, value) do{ \
		(void)sizeof(char[((option) == EMU_HINT_SPI_RAM ? \
			((value) >= 0 && (value) <= 128 && (((value) & ((value)-1)) == 0)) : \
			(option) == EMU_HINT_SD_TIMING ? ((value) >= 0 && (value) <= 3) : \
			(((option) == EMU_HINT_INTERLACE || (option) == EMU_HINT_WEAVE || \
				(option) == EMU_HINT_AREA_WEIGHTED || (option) == EMU_HINT_ESP8266 || \
				(option) == EMU_HINT_SPEED || (option) == EMU_HINT_UZELINK || \
				(option) == EMU_HINT_ESP8266_AP) && ((value) == 0 || (value) == 1))) ? 1 : -1]); \
		EMULATOR_HINT_MARKER((option), ((option) >= EMU_HINT_SPI_RAM ? (value) : ((value) ? (option) : 0U))); \
	}while(0)


	/*
	 * Deprecated functions
	 */
	 extern void DrawMap2(unsigned char x,unsigned char y,const char *map); // Use generalized DrawMap() function


#endif

