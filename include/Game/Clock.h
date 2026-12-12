#ifndef GITEN_GAME_CLOCK_H
#define GITEN_GAME_CLOCK_H

#include <rva.h>

#include <EnumDomain.h>
#include <Ints.h>

#include <stdio.h>

typedef enum ClockUpdate {
    CLOCK_UPDATE_NONE = 0,
    CLOCK_UPDATE_TICK = 1,
    CLOCK_UPDATE_MINUTE = 2,
    CLOCK_UPDATE_HOUR = 4,
    CLOCK_UPDATE_DAY = 8,
    CLOCK_UPDATE_MOON = 16,
} ClockUpdate;

typedef enum PartyTimerOutcome {
    PARTY_TIMER_INACTIVE = -1,
    PARTY_TIMER_UNCHANGED = 0,
    PARTY_TIMER_APPLIED = 1
} PartyTimerOutcome;

#define MOON_PHASE_COUNT 28
#define MOON_PHASE_TICKS 0x5f0
typedef enum MoonPhase {
    MOON_PHASE_NEW = 0,
    MOON_PHASE_FULL = 14,
    MOON_PHASE_AFTER_FULL = 15
} MoonPhase;

typedef struct GameClock {
    i32 days;
    u16 moonTicks;
    u8 moonPhase;
    u8 hour;
    u8 minute;
    u8 frames;
    u8 framesPerTick;
    u8 minuteStep;
    u16 minuteAcc;
    u16 minuteLimit;
} GameClock;

static __inline void ResetClockPhaseAndTime(GameClock* clock) {
    clock->moonPhase = MOON_PHASE_NEW;
    clock->hour = 0;
    clock->minute = 0;
}

#ifdef __cplusplus
extern "C" {
#endif

    extern GameClock g_clock;

    i16 AdvanceClock(u16 minutes);
    i16 TickClock(u16 minutes);
    void ApplyClockChanges(i16 changed);
    void ClearMoonFlags(void);
    i16 TickGameClock(i16 paused);

    i16 ApplyMoonPhase(struct CharacterCore* character, i16 moonPhase);

    i16 TickPartyTimers(u16 minutes);

    i16 GetMoonPhase(void);

    u32 GetClockMinutes(void);

    u16 TimeUntilMoonPhase(i16 phase);

    i16 GetMoonValue(i16 row);
    i32 ScaleByMoonValue(i32 value, i16 row, i16 percent);

    i16 LoadClock(FILE* fp);
    i16 SaveClock(FILE* fp);

    void InitClock(void);
    void LoadMoonTable(void);

#ifdef __cplusplus
}
#endif

#endif
