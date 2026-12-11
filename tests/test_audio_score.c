/* Compile the actual sequencer against mock APU registers. No alternate
 * score engine or game ROM changes. GPL-2.0-or-later. */
#include <assert.h>
#include <stdio.h>
#include "../src/audio.c"

/* A sentinel distinguishes no hardware write from a note attack/release. */
#define UNTOUCHED 0xffu
static void reset_registers(void) {
    NR11_REG=NR12_REG=NR13_REG=NR14_REG=UNTOUCHED;
    NR30_REG=NR31_REG=NR32_REG=NR33_REG=NR34_REG=UNTOUCHED;
    NR21_REG=NR22_REG=NR23_REG=NR24_REG=UNTOUCHED;
    NR41_REG=NR42_REG=NR43_REG=NR44_REG=UNTOUCHED;
}

/* Independent forward traversal. Keep the last explicit event in the
 * missed+current interval, or H when there was nothing to publish. */
static void expect_tick(uint8_t scene,unsigned origin,unsigned missed,uint8_t busy,uint8_t fraction) {
    const STTheme *song=&themes[scene];
    unsigned total=(unsigned)song->bars*16u,i,dest=(origin+missed)%total;
    uint8_t lead=H,bass=H,key,reply=R,drum;
    uint16_t pitch;
    const STBar *measure=&song->score[dest/16u];
    unsigned row=dest%16u;
    for(i=0u;i<=missed;i++){
        unsigned n=(origin+i)%total;
        const STBar *b=&song->score[n/16u];
        key=b->lead[n%16u];if(key!=H)lead=key;
        if(!(n&1u)){key=b->bass[(n%16u)/2u];if(key!=H)bass=key;}
    }
    reset_registers();
    sound_on=music_on=1u;music_scene=scene;remaining=attached=busy;
    active_cue=ST_AUDIO_COMBAT; /* Ordinary overlay, independent of the ending intro test. */
    bar=(uint8_t)(origin/16u);step=(uint8_t)(origin%16u);until_step=3u;
    music_clock=65530u;sys_time=(uint16_t)(music_clock+until_step+missed*song->step_frames+fraction);
    st_audio_tick();
    assert(music_clock==sys_time && until_step==song->step_frames-fraction);
    assert((unsigned)bar*16u+step==(dest+1u)%total && remaining==busy);
    if(lead==H)assert(NR11_REG==UNTOUCHED && NR12_REG==UNTOUCHED && NR13_REG==UNTOUCHED && NR14_REG==UNTOUCHED);
    else if(lead==R)assert(NR12_REG==0u && NR13_REG==UNTOUCHED && NR14_REG==UNTOUCHED);
    else{
        pitch=periods[lead&63u];
        assert(NR11_REG==song->duty && NR12_REG==(lead&64u?0x22u:song->envelope));
        assert(NR13_REG==(uint8_t)pitch && NR14_REG==(AUDHIGH_RESTART|(pitch>>8)));
    }
    if(bass==H){
        assert(NR31_REG==((!(row&1u)||missed)?0u:UNTOUCHED));
        assert(NR30_REG==UNTOUCHED && NR32_REG==UNTOUCHED && NR33_REG==UNTOUCHED && NR34_REG==UNTOUCHED);
    }
    else if(bass==R)assert(NR30_REG==0u && NR33_REG==UNTOUCHED && NR34_REG==UNTOUCHED);
    else{
        pitch=periods[bass+12u];
        assert(NR30_REG==0x80u && NR31_REG==0u && NR32_REG==0x40u);
        assert(NR33_REG==(uint8_t)pitch && NR34_REG==(AUDHIGH_RESTART|AUDHIGH_LENGTH_ON|(pitch>>8)));
    }
    /* Never catch up skipped replies/drums; only the destination row is
     * eligible, and neither auxiliary voice is touched by active music FX. */
    if(!busy && (row&1u))reply=measure->reply[row>>1];
    if(reply!=R){pitch=periods[reply];assert(NR21_REG==(AUDLEN_DUTY_25|32u) && NR22_REG==0x23u && NR23_REG==(uint8_t)pitch && NR24_REG==(AUDHIGH_RESTART|AUDHIGH_LENGTH_ON|(pitch>>8)));}
    else assert(NR21_REG==UNTOUCHED && NR22_REG==UNTOUCHED && NR23_REG==UNTOUCHED && NR24_REG==UNTOUCHED);
    drum=busy?0u:drums[measure->rhythm][row];
    if(drum){assert(NR41_REG==64u-kit[drum][0] && NR42_REG==kit[drum][1] && NR43_REG==kit[drum][2] && NR44_REG==(AUDHIGH_RESTART|AUDHIGH_LENGTH_ON));}
    else assert(NR41_REG==UNTOUCHED && NR42_REG==UNTOUCHED && NR43_REG==UNTOUCHED && NR44_REG==UNTOUCHED);
}

static void check_effects(void) {
    unsigned id, frames;
    st_audio_init();
    st_audio_set_music(0u);
    for (id=0; id<ST_AUDIO_CUE_COUNT; ++id) {
        st_audio_play(id);
        for (frames=0; remaining && frames<90; ++frames) {
            if (id>=ST_AUDIO_MOVE && id<=ST_AUDIO_CANCEL) assert(!vblank);
            else assert(vblank);
            if (vblank) vblank();
            ++sys_time;
            st_audio_tick();
        }
        assert(frames && !remaining && !vblank && !NR22_REG);
    }
    st_audio_play(ST_AUDIO_CONFIRM);
    assert(!vblank && !NR22_REG);
    st_audio_play(ST_AUDIO_SHIP);
    st_audio_play(ST_AUDIO_MOVE);
    assert(active_cue==ST_AUDIO_SHIP && vblank);
    st_audio_play(ST_AUDIO_REPAIR);
    assert(active_cue==ST_AUDIO_REPAIR && vblank);
    st_audio_set_enabled(0u);
    st_audio_tick();
    assert(!remaining && !vblank && NR52_REG==AUDENA_OFF);
}

/* Observe actual VBlank dispatch, including interleaved redraw ticks. */
static void check_rounds(void) {
    static const uint8_t shots[]={ST_AUDIO_COMBAT,ST_AUDIO_BEAM,ST_AUDIO_BURST,
                                  ST_AUDIO_MORGAN,ST_AUDIO_EVADE};
    unsigned i,damage,stop,frames;
    st_audio_set_enabled(1u);
    for(i=0u;i<sizeof(shots);i++)for(damage=0u;damage<4u;damage++)for(stop=0u;stop<2u;stop++){
        uint8_t seen=0u;
        st_audio_round(shots[i],damage,stop);
        assert(cues[shots[i]].count>=3u);
        while(remaining){
            const STFx *expected=part==0u?cues[shots[i]].notes:
                part==1u && damage?(damage&2u?hit:shield):alert;
            assert(part<3u && chain[part].notes==expected);
            seen|=1u<<part;
            vblank();
        }
        assert(seen==(1u<<(1u+!!damage+stop))-1u);
        st_audio_tick();
        assert(!vblank);
    }
    st_audio_round(ST_AUDIO_BURST,3u,1u);
    st_audio_play(ST_AUDIO_RESCUE);
    for(frames=0u;remaining && frames<90u;frames++){
        assert(!part && chain[0].notes==rescue);
        vblank();
    }
    st_audio_tick();
    assert(!remaining && !vblank);
}

static void check_ending(uint8_t scene,uint8_t cue) {
    st_audio_set_music(1u);
    st_audio_play(cue);
    st_audio_set_scene(scene);
    while(remaining){
        ++sys_time;
        st_audio_tick();
        assert(!bar && !step && !NR12_REG && !NR30_REG);
        vblank();
    }
    ++sys_time;
    st_audio_tick();
    assert(!vblank && !bar && step==1u);
    st_audio_set_scene(ST_MUSIC_TITLE);
    st_audio_set_scene(scene);
    ++sys_time;
    st_audio_tick();
    assert(!vblank && !remaining && step==1u);
}

int main(void) {
    unsigned scene,b,origin,missed,total,cases=0u;
    check_effects();
    check_rounds();
    check_ending(ST_MUSIC_VICTORY,ST_AUDIO_MOON);
    check_ending(ST_MUSIC_RETIREMENT,ST_AUDIO_RETIRE);
    check_ending(ST_MUSIC_DEFEAT,ST_AUDIO_LOSS);
    /* The bank-local search can stop at the start of a bar because both
     * voices explicitly attack or release there. Enforce on future music. */
    for(scene=1u;scene<ST_MUSIC_SCENE_COUNT;scene++){
        const STTheme *song=&themes[scene];
        for(b=0u;b<song->bars;b++)assert(song->score[b].lead[0]!=H && song->score[b].bass[0]!=H);
        total=(unsigned)song->bars*16u;
        for(origin=0u;origin<total;origin++){
            for(missed=0u;missed<=32u;missed++){
                expect_tick((uint8_t)scene,origin,missed,0u,0u);cases++;
                expect_tick((uint8_t)scene,origin,missed,1u,song->step_frames-1u);cases++;
            }
            expect_tick((uint8_t)scene,origin,2u*total+7u,0u,song->step_frames-1u);cases++;
        }
    }
    reset_registers();sound_on=music_on=1u;music_scene=ST_MUSIC_TITLE;
    music_clock=65535u;sys_time=0u;until_step=3u;bar=0u;step=1u;
    st_audio_tick();assert(until_step==2u && bar==0u && step==1u && NR14_REG==UNTOUCHED && NR34_REG==UNTOUCHED);
    printf("PASS: %u actual score transitions across eight themes, skipped attacks/rests, multi-bar loops, wraparound and effect ownership\n",cases);
    return 0;
}
