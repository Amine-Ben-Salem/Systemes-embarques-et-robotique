# Example: Play sounds from files in SD card

This code shows how to play sounds stored in an SD card. The driver is able to play correctly wav files with this format:
- **mono** audio
- 16 bits
- sampled at 41kHz

Other format will be either distorted or noisy. 

IMPORTANT:
- The library cuts the sound if its amplitude is below a certain level and that produces unpleasant audible cut effects.
- The library is more adapted to reproduce sounds with an amplitude always higher than this level.
- Then it should be nice to understand why it was done like that and redesign its implementation.

You can select and configure sounds to play from SD card from SerialMonitor interface

1. Copy all files located in TestSoundsForSDCard folder in the root of SD card, formated in FAT32
2. Compile, program and run this code 
3. Connect a serial terminal on SerialMonitor port and type one of these commands:

    - H or h  -> Display these informations

    - m  -> Set volume to min
    - M  -> Set volume to MAX
    - S or s  -> Stop sound
    
    - 1  -> Play sound 2023-G16-1.wav   (from 2023-antonovitch-himmiche)
    - 2  -> Play sound 2023-G16-2.wav (from 2023-antonovitch-himmiche)
    - 3  -> Play sound 2024-1.wav     (from 2024-riachy-filali)
    
    The next commands play the sound 3 but exported at different formats with [Audacity](https://www.audacityteam.org/)
    - 4  -> Test 24PCM format -> noisy
    - 5  -> Test 32PCM format -> like 0.5 x speed
    - 6  -> Test 16kHz 16bits mono -> like 2,56 x speed
    - 7  -> Test 32kHz 16 bits mono -> like 1,28 x speed
    - 8  -> Test 16kHz 16 bits stereo -> like 0.5 x speed