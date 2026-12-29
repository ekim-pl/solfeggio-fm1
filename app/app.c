/* SPDX-License-Identifier: MPL-2.0
 * Adapted from fm1-base/template, Copyright (C) 2026 Charles Vestal */
#include "fastmath.h"
#define SOL_SINE(t) fm_sin_turns(t)
#include "../core/include/effects.h"
#include "../core/include/cabin_render.h"

static SolScene scene;
static SolEngine synth;
static SolPlan plans[2];
/* Bit 0 indexes the plan. The upper bits change when the phase must restart. */
static volatile unsigned published, playing;
static SolFx fx,controls[2];
static const SolCabinConfig cabin_default={12345,{60,65,40}};
static SolCabinConfig cabin_config,cabin_controls[2];
static unsigned cabin_tone_level,cabin_tones[2],cabin_bank;
static unsigned rendered_revision, scene_revision;
static volatile unsigned linked;
static unsigned selected,dirty,redraw,last_keys,last_buttons;
static unsigned nine_layers[2];
static char notice[26];
static uint32_t notice_start;
static const uint8_t sol_keys[9]={7,9,11,12,14,16,18,19,21};

#if !defined(SOL_PANEL_TRIAL) && !defined(SOL_LINK_TRIAL)
#define SOL_AUTOMATION 1
#include "../core/include/mood.h"
static SolMood mood,undo_mood,auto_mood,undo_auto,mood_plan[2];
static unsigned theme,view,freeze_mode,focus_lane,evolve,undo_ready,rec_hold,gesture;
static uint32_t last_change,last_evolve,rec_start;
static volatile unsigned capture_wave;
static volatile float wave[112];
#include "../core/include/project.h"
static SolProject project PLAT_POOL;
/* Flash verification runs only in STOP. SESSION capture and Composer playback
   are mutually exclusive. Republish before every Composer start after I/O. */
/* Score playback and storage/session editing use this pool at different times. */
enum { SCORE_FRAMES=256 };
static union {
    SolProject scratch;
    struct {
        SolScore score_plan[2];
        float drums[SCORE_FRAMES],tones[SCORE_FRAMES];
    } playback;
} work PLAT_POOL;
_Static_assert(sizeof work==sizeof(SolProject),"score buffers must fit in project scratch");
static unsigned project_slot,variant_slot,project_run,logging,replay_at,arrange_at,last_degree;
static uint32_t project_start;
static volatile unsigned resume_pending;
static void project_event(unsigned kind,unsigned index,unsigned value);
#include "automation.h"
#include "rack_state.h"
static unsigned external_notes,composing,composer_track;
#include "live_keys.h"
#include "drum_state.h"
#include "score_state.h"
#include "../core/include/soundscape.h"
static SolSoundscape landscape,landscape_plan[2];
static SolLandscapeState ambience PLAT_POOL;
#endif

static unsigned sol_mask(void) {
    unsigned mask=0;
    for (unsigned i=0;i<9;i++) mask|=(unsigned)scene.ch[i].on<<i;
    return mask;
}

/* One main-loop writer, one interrupt reader on the same core. Publish the
   inactive plan only once it is complete. A level edit leaves the clock alone. */
static void publish_mix(int restart,int scene_edit) {
    unsigned next=1u-(published&1u);
#ifdef SOL_AUTOMATION
    timeline_plan[next]=timeline;
    landscape_plan[next]=landscape;
    mood_plan[next]=mood;
    for (unsigned i=0;i<2;i++)
        landscape_plan[next].level[i]=sol_mood_level(&mood,MOOD_A+i,landscape.level[i]);
    programmed[next]=0;
    /* Automation protection takes precedence on programmed lanes. */
    for (unsigned i=0;i<TRACKS;i++) {
        for (unsigned j=0;j<timeline.lane[i].length;j++)
            if (timeline.lane[i].point[j].level) {
                programmed[next]|=1u<<i;
                if (!mood.lock[MOOD_AUTO] || mood.lock[i]) break;
                mood_plan[next].lock[i]=mood.lock[MOOD_AUTO];
                mood_plan[next].held[i]=sol_mood_delta(&auto_mood,i);
                mood_plan[next].offset[i]=auto_mood.offset[i];
                break;
            }
    }
#endif
    controls[next]=fx;
    cabin_controls[next]=cabin_config;
    cabin_tones[next]=cabin_tone_level;
    if (restart) sol_prepare_fx(&plans[next],&scene,&fx,44100);
    else {
        plans[next]=plans[1u-next];
        sol_levels(&plans[next],&scene);
    }
#ifdef SOL_AUTOMATION
    if (composing) sol_composer_tones(sol_audible(&project.s),&plans[next],&controls[next]);
#endif
    nine_layers[next]=1;
    for (unsigned i=0;i<9;i++) if (plans[next].mod[i].gain<=0) nine_layers[next]=0;
    __asm__ volatile("" ::: "memory");
    published=((published&~1u)+(restart?2u:0u))|next;
    if (scene_edit) {
        scene_revision=(scene_revision+1)&16383u;
        dirty=1;
    }
    redraw=1;
}

static void publish_scene(int restart) { publish_mix(restart,1); }

#ifdef SOL_AUTOMATION
#define SOL_BG (theme==1?RGB(245,248,251):theme==2?RGB(4,3,9):RGB(10,18,29))
#define SOL_INK (theme==1?RGB(12,30,51):theme==2?RGB(232,166,123):RGB(228,241,248))
#define SOL_MINT (theme==1?RGB(0,103,87):theme==2?RGB(220,103,70):RGB(108,235,191))
#define SOL_DIM (theme==1?RGB(58,79,98):theme==2?RGB(165,119,109):RGB(146,169,190))
#define SOL_TILE (theme==1?RGB(208,222,230):theme==2?RGB(47,25,30):RGB(30,46,63))
#else
#define SOL_BG RGB(10,18,29)
#define SOL_INK RGB(228,241,248)
#define SOL_MINT RGB(108,235,191)
#define SOL_DIM RGB(146,169,190)
#define SOL_TILE RGB(30,46,63)

#endif
static char *sol_num(unsigned n,char *end) {
    *--end=0;
    do { *--end='0'+n%10; } while ((n/=10));
    return end;
}
/* Reuse the platform's boot probe and its allowlist. Do not query flash
   again while running or expose the chip UID. */
static uint32_t sol_jedec;
#ifdef PLAT_HOST
static const int sol_flash_allowed=1;
#else
#include "../base/device/fm1_flash_ok.h"
static int sol_flash_allowed;
static int sol_check_flash(uint32_t id) {
    sol_jedec=id;
    sol_flash_allowed=FM1B_FLASH_JEDEC_OK(id);
    return sol_flash_allowed;
}
#undef FM1B_FLASH_JEDEC_OK
#define FM1B_FLASH_JEDEC_OK(id) sol_check_flash(id)
#endif
#include "store.h"
#include "transport.h"
#ifdef SOL_AUTOMATION
static void poll_live_keys(void);
static void viewer_release(void);
static unsigned control,clock_send,learn,viewer_seq,viewer_seen;
#endif
#include "screen.h"
#include "pages.h"
static unsigned tuning_open;
#include "transfer.h"
#ifdef SOL_AUTOMATION
#include "performance.h"
#include "remote_ui.h"
static unsigned transfer_next,transfer_time;
#include "display.h"
#include "bluetooth.h"
static void nav_init(void);
static int project_request(const uint8_t *,unsigned);
#endif

void app_init(void) {
#ifndef SOL_NO_SCREEN
    screen_reset(SCREEN_OFF);
#endif
    page=MIXER;
    parts=armed=confirm=0;
    linked=playing=last_keys=last_buttons=0;
    tuning_open=0;
    selected=4;
    notice[0]=0;
    run_number=0;
#ifdef SOL_AUTOMATION
    auto_mood=mood=sol_mood_default();
    theme=view=freeze_mode=focus_lane=evolve=undo_ready=rec_hold=gesture=capture_wave=0;
    memset(&project,0,sizeof project);
    project.s.seconds=8;
    transfer_next=0;
    performance_reset();
    last_degree=18;
    project_slot=variant_slot=project_run=logging=replay_at=arrange_at=resume_pending=0;
    rack_init();
    composing=composer_track=score_bank=score_cursor=part_cursor=0;
    score_tick=score_pattern=score_part=overdub=record_keys=notes_saved=0;
    key_init();
    drum_init();
    timeline_init();
    landscape=(SolSoundscape){{SOL_SURF,SOL_WOODS},{0,0},100,0};
#endif
    reset_transport();
    cabin_config=cabin_default;
    cabin_tone_level=cabin_bank=0;
    scene_revision=0;
    load_store();
#ifdef SOL_AUTOMATION
    bt_init();
    nav_init();
#endif
    publish_scene(1);
    dirty=0;
}

#include "link.h"

void app_say(const char *a,const char *b) {
    unsigned n=0;
    while (a && *a && n<24) notice[n++]=*a++;
    if (b && *b) notice[n++]=' ';
    while (b && *b && n<25) notice[n++]=*b++;
    notice[n]=0;
    notice_start=plat_ms();
    redraw=1;
}

static unsigned sol_limit(int x,int lo,int hi) { return x<lo ? lo : x>hi ? hi : x; }
#include "tuning_ui.h"
#ifdef SOL_AUTOMATION
static void poll_live_keys(void) {
    midi_clock();
    if ((page==LIVE_KEYS || page==COMPOSER_PAGE) && playing && !parts) key_scan(plat_keys());
}
#include "rack_ui.h"
#include "keys_ui.h"
#include "drum_ui.h"
#include "timeline_ui.h"
#include "soundscape_ui.h"
#include "mood_ui.h"
static void composer_enter(unsigned keys);
#include "project_ui.h"
#include "score_ui.h"
#include "composer_ui.h"
#include "project_link.h"
#include "navigation.h"
#include "launcher.h"
#endif
static void sol_input(void) {
    freeze_errors();
#ifdef SOL_AUTOMATION
    if (!playing && keyboard.serial) key_clear();
#endif
    uint32_t btn=plat_buttons(), keys=plat_keys();
#ifdef SOL_AUTOMATION
    unsigned physical=btn;
    bt_tick();
    screen_expire();
    if (parts || page==GLOBAL || page==SETTINGS_PAGE || page==BT_PAGE || btn) viewer_release();
    else btn|=viewer_buttons|viewer_taps;
    viewer_taps=0;
#endif
    unsigned hit=btn&~last_buttons, down=keys&~last_keys;
#ifdef SOL_AUTOMATION
    if (page==DRUM_PAGE && keys!=last_keys) redraw=1;
#endif
    last_buttons=btn; last_keys=keys;
    int browse=plat_enc(EN_PRESET), algo=plat_enc(EN_ALGO);
    int d=plat_enc(EN_SELECT);
    int level=plat_enc(EN_K1), depth=plat_enc(EN_K2), step=plat_enc(EN_K3), seed=plat_enc(EN_K4);
#ifdef SOL_AUTOMATION
    if (parts) nav_cancel();
#endif
    if (restore_keys(hit)) return;
#ifdef SOL_AUTOMATION
    if (!linked || playing || parts || !plat_usb_alive()) transfer_next=0;
    d+=viewer_delta[0]; algo+=viewer_delta[1]; browse+=viewer_delta[2];
    level+=viewer_delta[3]; depth+=viewer_delta[4]; step+=viewer_delta[5]; seed+=viewer_delta[6];
    memset(viewer_delta,0,sizeof viewer_delta);
    midi_receive();
    if (overdub) {
        if (!playing) score_finish();
        else score_notes(external_notes|((page==COMPOSER_PAGE || page==LIVE_KEYS)?keys:0));
    }
    if (nav_input(physical,btn,&hit,keys,down,browse,d,algo||level||depth||step||seed)) return;
#else
    midi_controls();
#endif
    if (confirm && (hit&(1u<<B_HOME))) { confirm=0; notice[0]=0; page=MIXER; redraw=1; return; }
    if (browse || algo || d || level || depth || step || seed || down ||
        (hit&~((1u<<B_SAVE)|(1u<<B_SEL)))) {
        confirm=0; notice[0]=0; redraw=1;
    }
#ifdef SOL_AUTOMATION
    if (page==BT_PAGE && !parts) {
        mood_tick();
        if (hit&(1u<<B_PLAY)) play_toggle(0);
        if (hit&(1u<<B_GLO)) {
            linked=!linked;
            if (!linked) traffic_left=0;
        }
        bt_input(hit,d,level,depth,step,seed);
        if (hit==(1u<<B_SAVE) && hit==btn) save_prefs(1);
        return;
    }
    if ((page==TONE_SEQ || page==SONG_PAGE) && !parts) {
        score_input(hit,down,browse,d,algo,level,depth,step,seed);
        return;
    }
    if (page==COMPOSER_PAGE && !parts) {
        composer_input(hit,keys,browse,d,algo,level,depth,step,seed);
        return;
    }
    if (composing && page==MODES && !parts) {
        if (hit&(1u<<B_PLAY)) play_toggle(0);
        if (hit&((1u<<B_ARP)|(1u<<B_SEL))) nav_open(COMPOSER_PAGE,keys);
        if (level || depth || step || seed || algo) tune_layer(level,depth,step,seed,algo);
        return;
    }
    if (page==PROJECT_PAGE && !parts) {
        project_input(hit,keys,down,browse,d,level,depth,step,seed);
        return;
    }
    mood_tick();
    if (page==MOOD_PAGE && (hit&(1u<<B_LFO))) {
        page=PROJECT_PAGE;
        capture_wave=rec_hold=0;
        return;
    }
    if (!parts && page==MIXER && (hit&(1u<<B_HOME))) {
        page=MOOD_PAGE;
        freeze_mode=0;
        return;
    }
    if (page==MOOD_PAGE && !parts) {
        if (hit&((1u<<B_HOME)|(1u<<B_ENV)|(1u<<B_SEQ)|(1u<<B_OCTDN)|(1u<<B_OCTUP)|(1u<<B_FX))) {
            rec_hold=capture_wave=0;
            page=MIXER;
            if (hit&(1u<<B_HOME)) return;
        } else {
            mood_input(btn,hit,down,browse,d,level,depth,step,seed);
            return;
        }
    }
    if (page==MIXER && (hit&(1u<<B_OCTDN))) {
        page=RACK_PAGE;
        redraw=1;
        return;
    }
    if (page==RACK_PAGE) {
        rack_input(hit,browse,d,level,depth,step,seed);
        return;
    }
    if (page==MIXER && (hit&(1u<<B_OCTUP))) {
        page=DRUM_PAGE;
        drum_view=KIT_VIEW;
        redraw=1;
        return;
    }
    if (page==DRUM_PAGE) {
        drum_input(hit,down,browse,algo,d,level,depth,step,seed);
        return;
    }
    if (page==MIXER && (hit&(1u<<B_SEL))) {
        page=LIVE_KEYS;
        key_mask=keys;
        notice[0]=0;
        redraw=1;
        return;
    }
    if (page==LIVE_KEYS) {
        key_input(hit,keys,browse,algo,level,depth,step,seed);
        return;
    }
    if (page==CABIN && (hit&(1u<<B_SEL))) {
        page=SOUNDSCAPE;
        redraw=1;
        return;
    }
    if (page==SOUNDSCAPE) {
        if (hit&(1u<<B_HOME)) { page=MIXER; return; }
        if (hit&((1u<<B_SEL)|(1u<<B_ENV))) { page=CABIN; redraw=1; return; }
        if (hit&(1u<<B_SEQ)) { page=TIMELINE; return; }
        if (hit&(1u<<B_PLAY)) play_toggle(1);
        if (hit&(1u<<B_GLO)) {
            linked=!linked;
            if (!linked) traffic_left=0;
        }
        if (hit&(1u<<B_SAVE)) app_say("SOUNDSCAPE IN RAM","");
        soundscape_input(browse,d,level,depth,step,seed,algo);
        return;
    }
    if (page==CABIN && (hit&(1u<<B_SEQ))) { page=TIMELINE; return; }
    if (page==TIMELINE) {
        if (hit&((1u<<B_HOME)|(1u<<B_SEQ)|(1u<<B_ENV))) {
            replace_mode=REC_OFF;
            setup=0;
            page=(hit&(1u<<B_HOME))?MIXER:CABIN;
            return;
        }
        if (hit&(1u<<B_PLAY)) play_toggle(1);
        if (hit&(1u<<B_SAVE)) app_say("TIMELINE IN RAM","");
        if (hit&(1u<<B_GLO)) {
            linked=!linked;
            if (!linked) traffic_left=0;
        }
        timeline_input(hit,down,browse,algo,d,level,depth,step,seed);
        return;
    }
#endif
    if (hit&(1u<<B_HOME)) page=MIXER;
    if (hit&(1u<<B_EDIT)) page=page==GLOBAL?MIXER:GLOBAL;
    if (hit&(1u<<B_ARP)) { tuning_open=0; page=page==MODES?MIXER:MODES; }
    if (hit&(1u<<B_SEQ)) page=(page>=METERS && page<=FX_METERS)?DEVICE_INFO:page==DEVICE_INFO?MIXER:METERS;
    if (hit&(1u<<B_FX)) page=SPACE;
    if (hit&(1u<<B_LFO)) page=TEXTURE;
    if (hit&(1u<<B_ENV)) {
        page=page==SESSION?CABIN:SESSION;
        cabin_bank=0;
    }
    if (hit&(1u<<B_REC)) {
        uint32_t seed=scene.ch[selected].seed;
        sol_random(&seed);
        scene.ch[selected].seed=1+seed%9999;
        publish_scene(1);
        if (page!=MODES) page=MIXER;
    }
    if (browse) { slot=sol_limit((int)slot+browse,0,N_USER+N_FACTORY-1); page=BANK; }
    if (hit&(1u<<B_GLO)) {
        linked=!linked;
        if (!linked) traffic_left=0;
        redraw=1;
    }
    if (hit&(1u<<B_PLAY)) {
        play_toggle(page==CABIN);
        notice[0]=0;
        redraw=1;
    }
    if (hit==(1u<<B_SAVE) && btn==hit) save_action();
    if (page==BANK && (hit&(1u<<B_SEL))) {
        if (slot<N_USER && !bank.records[slot][0]) app_say("EMPTY SLOT","");
        else if (!dirty || confirmed(DISCARD)) {
            if (load_slot()) {
                page=MIXER; notice[0]=0; selected=0;
                while (selected<8 && !scene.ch[selected].on) selected++;
                publish_scene(1);
                dirty=0;
            } else app_say("INVALID SCENE","");
        }
    }
    if (page==METERS || page==RUN_METERS || page==FX_METERS) {
        if (d) page=sol_limit((int)page+d,METERS,FX_METERS);
        return;
    }
    if (page==GLOBAL) {
        if (level) restore_on=level>0;
        if (depth) midi_on=depth>0;
#ifndef SOL_NO_SCREEN
#ifdef SOL_AUTOMATION
        if (algo && screen_status) {
            display_allowed=algo>0;
            dash.pending=display_sent=meter_request=0;
            redraw=1;
        }
        if (step<0) control=0;
        if (step>0 && screen_status) control=1;
        if (seed) { clock_send=seed>0; clock_ticks=0; }
        if (hit&(1u<<B_SEL)) { learn=midi_on && !learn; redraw=1; }
#endif
        if (step<0) screen_reset(SCREEN_OFF);
        if (step>0 && !screen_status) screen_reset(SCREEN_READY);
#endif
        return;
    }
    if (page==MODES) {
        if (d) selected=sol_limit((int)selected+d,0,8);
        if (hit&(1u<<B_SEL)) { tuning_open^=1; redraw=1; }
        if (tuning_open) {
            if (level || depth || step || seed || algo) tune_layer(level,depth,step,seed,algo);
            return;
        }
        if (level || depth || step || seed) edit_profile(level,depth,step,seed);
        return;
    }
    if (page==CABIN) {
        if (d) cabin_bank=d>0;
        if (level || depth || step || seed || algo) {
            int delta[]={level,depth,step,seed};
            unsigned first=cabin_bank ? SOL_CABIN_WIND : SOL_CABIN_WINDOW;
            unsigned count=cabin_bank ? 4 : 3;
            for (unsigned i=0;i<count;i++) {
                uint8_t *value=&cabin_config.levels[first+i];
                *value=sol_limit(*value+delta[i],0,100);
            }
            unsigned current=playing && !cabin_requested ? 100 : cabin_tone_level;
            cabin_tone_level=sol_limit((int)current+(cabin_bank?0:seed),0,100);
            uint8_t *room=&cabin_config.levels[SOL_CABIN_ROOM];
            *room=sol_limit(*room+algo,0,100);
            publish_mix(0,0);
            if (playing) cabin_requested=1;
        }
        return;
    }
    if (page>=SESSION) {
        if (d) selected=sol_limit((int)selected+d,0,8);
        if (level || depth || step || seed || algo) edit_space(level,depth,step,seed,algo);
        return;
    }
    if (page!=MIXER) return;
    for (unsigned i=0;i<9;i++) if (down&(1u<<sol_keys[i])) {
        selected=i;
        if (sol_mask()!=(1u<<i)) {
            scene.ch[i].on^=1;
            publish_scene(0);
        } else app_say("KEEP ONE LAYER","");
    }
    if (d) { selected=sol_limit((int)selected+d,0,8); redraw=1; }
    SolChannel *c=&scene.ch[selected];
    int length=algo;
    if (level || depth || step || seed || length) {
        c->level=sol_limit(c->level+level,0,100);
        c->depth=sol_limit(c->depth+depth,0,100);
        c->step=sol_limit(c->step+step,0,3);
        c->seed=sol_limit(c->seed+seed,1,9999);
        scene.duration=sol_limit(scene.duration+length,0,3);
#ifdef SOL_AUTOMATION
        if (midi_on && level) midi_send3(0xb0,learn_cc<128 && selected==learn_target?learn_cc:20+selected,(c->level*127+50)/100);
        if (midi_on && depth) midi_send3(0xb0,29+selected,(c->depth*127+50)/100);
#endif
        publish_scene(depth || step || seed || length);
    }
}
void app_input_only(void) { sol_input(); }
void app_ui_init(void) { redraw=1; plat_glow(1); }

void app_frame(void) {
    sol_input();
    if (notice[0] && plat_ms()-notice_start>1400) { notice[0]=0; redraw=1; }
    static unsigned shown_time,shown_play;
    if (shown_time!=remaining || shown_play!=playing) {
        shown_time=remaining; shown_play=playing; redraw=1;
    }
    static uint32_t last_meter;
#ifdef SOL_AUTOMATION
    static uint32_t last_blit;
    if (playing && pressure && plat_ms()-last_blit<125u) return;
    if (page==MOOD_PAGE && playing && !pressure && plat_ms()-last_meter>=100) {
        last_meter=plat_ms();
        redraw=1;
    }
    if (page==RACK_PAGE && playing && plat_ms()-last_meter>=200u) {
        last_meter=plat_ms();
        redraw=1;
    }
    if (playing && pressure && plat_ms()-last_meter<500u && !redraw) return;
#endif
    if (page>=METERS && page<=DEVICE_INFO && plat_ms()-last_meter>=250) { last_meter=plat_ms(); redraw=1; }
#ifdef SOL_AUTOMATION
    if ((page==TIMELINE || page==DRUM_PAGE || page==COMPOSER_PAGE || page==TONE_SEQ || page==SONG_PAGE) && playing && plat_ms()-last_meter>=75) { last_meter=plat_ms(); redraw=1; }
#endif
    if (!redraw) return;
    redraw=0;
#ifdef SOL_AUTOMATION
    last_blit=plat_ms();
    capture_wave=page==MOOD_PAGE && view<2 && !pressure;
#endif
    unsigned leds=0;
#ifdef SOL_AUTOMATION
    draw_status();
#else
    char num[12];
    cv_begin(240,40,SOL_BG);
    cv_text(9,6,&FONT_M,"SOL-1",SOL_MINT);
    cv_text(83,12,&FONT_B,playing?"PLAY":"STOP",SOL_INK);
    cv_text(158,12,&FONT_B,linked?"LINK ON":"LINK OFF",linked?SOL_MINT:SOL_DIM);
    sol_blit(0,0);
#endif
    for (unsigned i=0;i<9;i++) if (scene.ch[i].on) leds|=1u<<sol_keys[i];
    unsigned button_leds=(playing<<B_PLAY)|(linked<<B_GLO)|(dirty<<B_SAVE);
#ifdef SOL_AUTOMATION
    if (page==TIMELINE && replace_mode>=REC_ARMED &&
        (replace_mode==REC_WRITING || (plat_ms()/300u)%2u)) button_leds|=1u<<B_REC;
#endif
#ifdef SOL_AUTOMATION
    if (!parts && (page==BT_PAGE || page==HOME_PAGE || page==SETTINGS_PAGE)) {
        sol_leds(button_leds,0);
        if (page==BT_PAGE) draw_bluetooth();
        else if (page==HOME_PAGE) draw_home();
        else draw_settings();
        return;
    }
    if (overdub) button_leds|=1u<<B_REC;
    if ((page==TONE_SEQ || page==SONG_PAGE) && !parts) { draw_score(button_leds); return; }
    if (page==COMPOSER_PAGE && !parts) { draw_composer(button_leds); return; }
    if (page==PROJECT_PAGE && !parts) { draw_project(button_leds); return; }
    if (page==MOOD_PAGE && !parts) { draw_mood(button_leds); return; }
    if (page==DRUM_PAGE && !parts) {
        unsigned lit=0,dim=0;
        if (drum_view>=STEP_VIEW) {
            unsigned base=drum_cursor&~15u,at=drum_head[drum_lane];
            for (unsigned i=0;i<16;i++)
                if (score_drum_on(drum_lane,base+i)) dim|=1u<<i;
            lit=1u<<(drum_cursor-base);
            if (playing && at>=base && at<base+16) lit|=1u<<(at-base);
        } else { dim=63; lit=(last_keys&63u)|(1u<<drum_lane); }
        sol_lights((linked<<B_GLO)|(playing?LED_PLAY_GREEN:0),lit,0,dim,1);
        draw_drums();
        return;
    }
    if (page==LIVE_KEYS && !parts) {
        unsigned roots=0;
        for (unsigned i=0;i<NKEYS;i+=sol_key_period(key_scale)) roots|=1u<<i;
        sol_lights((linked<<B_GLO)|(playing?LED_PLAY_GREEN:0),key_mask,0,roots,1);
        draw_keys();
        return;
    }
#endif
    sol_leds(button_leds,leds);
    if (parts) { draw_restore(); return; }
    if (page==MODES) { if (tuning_open) draw_tuning(); else draw_profile(); return; }
    if (page==METERS) { draw_meters(); return; }
    if (page==DEVICE_INFO) { draw_info(); return; }
    if (page==RUN_METERS) { draw_run(); return; }
    if (page==FX_METERS) { draw_fx_peaks(); return; }
#ifdef SOL_AUTOMATION
    if (page==RACK_PAGE) { draw_rack(); return; }
    if (page==SOUNDSCAPE) { draw_soundscape(); return; }
    if (page==TIMELINE) { draw_timeline(); return; }
#endif
    if (page==CABIN) { draw_cabin(); return; }
    if (page>=SESSION && page<=TEXTURE) { draw_space(); return; }
    if (page!=MIXER) { draw_page(); return; }
#ifdef SOL_AUTOMATION
    draw_mixer();
#else
    /* Retain the original mixer for the historical RAM panel fixture. */
    cv_begin(240,108,SOL_BG);
    for (unsigned i=0;i<9;i++) {
        int x=8+(i%3)*76, y=(i/3)*36;
        SolChannel c=scene.ch[i];

        cv_rect(x,y,71,32,selected==i?SOL_MINT:SOL_TILE);
        cv_rect(x+2,y+2,67,28,c.on?RGB(15,77,73):SOL_TILE);
        cv_text(x+10,y+5,&FONT_B,sol_num(sol_hz[i],num+12),c.on?SOL_INK:SOL_DIM);
        cv_text(x+41,y+8,&FONT_XS,"Hz",SOL_DIM);
        if (c.on) cv_rect(x+2,y+28,c.level*67/100,2,SOL_MINT);
    }
    sol_blit(0,40);
    cv_begin(240,92,SOL_BG);
    SolChannel c=scene.ch[selected];
    const char *labels[]={"LEVEL","0.1 Hz","MS","SEED"};
    unsigned vals[]={c.level,c.depth,sol_ms[c.step],c.seed};
    for (int k=0;k<4;k++) {
        cv_text(9+k*59,7,&FONT_XS,labels[k],SOL_DIM);
        cv_text(9+k*59,23,&FONT_M,sol_num(vals[k],num+12),SOL_INK);
    }
    cv_rect(8,57,224,1,SOL_TILE);
    if (notice[0]) cv_text(9,66,&FONT_B,notice,SOL_MINT);
    else {
        int x=cv_text(9,66,&FONT_B,sol_num(sol_seconds[scene.duration],num+12),SOL_MINT);
        cv_text(x+3,66,&FONT_B,"S LOOP",SOL_DIM);
        x=cv_text(93,66,&FONT_B,slot<N_USER?"U":"F",SOL_DIM);
        cv_text(x+1,66,&FONT_B,sol_num(slot%32+1,num+12),SOL_INK);
        cv_text(137,66,&FONT_B,profile_names[fx.profile>>3],SOL_DIM);
        if (dirty) cv_text(216,66,&FONT_B,"*",SOL_MINT);
    }
    sol_blit(0,148);
#endif
}

#ifdef PLAT_HOST
int app_expect(const char *what,int *got) {
    SolChannel c=scene.ch[selected];
#ifdef SOL_AUTOMATION
    if (bt_expect(what,got) || nav_expect(what,got)) return 1;
#endif
    if (!strcmp(what,"link")) *got=linked;
    else if (!strcmp(what,"screen")) *got=screen_status;
    else if (!strcmp(what,"playing")) *got=playing;
#ifdef SOL_AUTOMATION
    else if (!strcmp(what,"control")) *got=control;
    else if (!strcmp(what,"external")) *got=external_notes;
    else if (!strcmp(what,"learn_cc")) *got=learn_cc;
    else if (!strcmp(what,"clock_send")) *got=clock_send;
    else if (!strcmp(what,"composer")) *got=page==COMPOSER_PAGE;
    else if (!strcmp(what,"tone_seq")) *got=page==TONE_SEQ;
    else if (!strcmp(what,"song_page")) *got=page==SONG_PAGE;
    else if (!strcmp(what,"tone_step")) *got=edit_pattern()->tone[selected].level[score_cursor];
    else if (!strcmp(what,"parts_count")) *got=score_data()->parts;
    else if (!strcmp(what,"active_pattern")) *got=score_pattern;
    else if (!strcmp(what,"overdub")) *got=overdub;
    else if (!strcmp(what,"loop_keys")) {
        *got=0;
        for (unsigned i=0;i<64;i++) *got|=edit_pattern()->notes[i];
    }
    else if (!strcmp(what,"composer_track")) *got=composer_track;
    else if (!strcmp(what,"audible")) *got=sol_audible(&project.s);
    else if (!strcmp(what,"project_page")) *got=page==PROJECT_PAGE;
    else if (!strcmp(what,"project_mode")) *got=project.s.mode;
    else if (!strcmp(what,"events")) *got=project.s.count;
    else if (!strcmp(what,"project_gen")) *got=project.s.generation;
    else if (!strcmp(what,"logging")) *got=logging;
    else if (!strcmp(what,"variant_mask")) *got=project.s.used;
    else if (!strcmp(what,"arrange_at")) *got=arrange_at;
    else if (!strcmp(what,"replayed")) *got=replay_at;
    else if (!strcmp(what,"resume_step")) *got=project.s.clock[0].step;
    else if (!strcmp(what,"beat_resumed")) *got=drum_head[0]>=project.s.beat[0].step && project.s.beat[0].step>0;
    else if (!strcmp(what,"mood_home")) *got=page==MOOD_PAGE;
    else if (!strcmp(what,"theme")) *got=theme;
    else if (!strcmp(what,"view")) *got=view;
    else if (!strcmp(what,"mood_lock")) *got=mood.lock[focus_lane];
    else if (!strcmp(what,"mood")) *got=mood.macro[0];
    else if (!strcmp(what,"proposal")) *got=mood.proposal;
    else if (!strcmp(what,"variant")) *got=mood.variant;
    else if (!strcmp(what,"evolve")) *got=evolve;
    else if (!strcmp(what,"rack_cost")) *got=rack_plans[rack_index].cost;
    else if (!strcmp(what,"held_notes")) {
        *got=0;
        for (unsigned i=0;i<SOL_POLYPHONY;i++) *got+=keyboard.note[i].held;
    }
    else if (!strcmp(what,"rack_page")) *got=page==RACK_PAGE;
    else if (!strcmp(what,"drum_page")) *got=page==DRUM_PAGE;
    else if (!strcmp(what,"drum_track")) *got=drum_lane;
    else if (!strcmp(what,"drum_cursor")) *got=drum_cursor;
    else if (!strcmp(what,"drum_on")) *got=score_drum_on(drum_lane,drum_cursor);
    else if (!strcmp(what,"drum_length")) *got=rhythm.lane[drum_lane].length;
    else if (!strcmp(what,"keys_page")) *got=page==LIVE_KEYS;
    else if (!strcmp(what,"keys_solo")) *got=playing && solo_keys;
    else if (!strcmp(what,"keys_scale")) *got=key_scale;
    else if (!strcmp(what,"key_pitch")) *got=latest_key()?latest_key()->pitch.first:0;
    else if (!strcmp(what,"key_partner")) *got=latest_key()?latest_key()->pitch.second:0;
    else if (!strcmp(what,"keys_octave")) *got=key_octave;
    else if (!strcmp(what,"keys_timbre")) *got=keyboard.timbre;
    else if (!strcmp(what,"keys_sine")) *got=key_sine;
    else if (!strcmp(what,"timeline")) *got=page==TIMELINE;
    else if (!strcmp(what,"track")) *got=track;
    else if (!strcmp(what,"length")) *got=timeline.lane[track].length;
    else if (!strcmp(what,"span")) *got=timeline.lane[track].span;
    else if (!strcmp(what,"head")) *got=playhead[track];
    else if (!strcmp(what,"cursor")) *got=cursor;
    else if (!strcmp(what,"bpm")) *got=timeline.bpm;
    else if (!strcmp(what,"point")) *got=timeline.lane[track].point[cursor].level-1;
    else if (!strcmp(what,"curve")) *got=timeline.lane[track].point[cursor].curve;
    else if (!strcmp(what,"sync")) *got=timeline.lane[track].sync;
    /* Preserve the three-state host interface and expose the write gate separately. */
    else if (!strcmp(what,"replace")) *got=replace_mode>=REC_ARMED?2:replace_mode;
    else if (!strcmp(what,"recording")) *got=replace_mode==REC_WRITING;
    else if (!strcmp(what,"record_in")) *got=record_first;
    else if (!strcmp(what,"record_out")) *got=record_last;
    else if (!strcmp(what,"automated")) *got=automated[track];
#endif
    else if (!strcmp(what,"cabin_page")) *got=page==CABIN;
    else if (!strcmp(what,"cabin_playing")) *got=playing && cabin_running;
    else if (!strcmp(what,"cabin_window")) *got=cabin_config.levels[SOL_CABIN_WINDOW];
    else if (!strcmp(what,"cabin_roof")) *got=cabin_config.levels[SOL_CABIN_ROOF];
    else if (!strcmp(what,"cabin_tones")) *got=cabin_tone_level;
    else if (!strcmp(what,"cabin_bank")) *got=cabin_bank;
    else if (!strcmp(what,"wind")) *got=cabin_config.levels[SOL_CABIN_WIND];
    else if (!strcmp(what,"thunder")) *got=cabin_config.levels[SOL_CABIN_THUNDER];
    else if (!strcmp(what,"vinyl")) *got=cabin_config.levels[SOL_CABIN_VINYL];
    else if (!strcmp(what,"tape")) *got=cabin_config.levels[SOL_CABIN_TAPE];
    else if (!strcmp(what,"room")) *got=cabin_config.levels[SOL_CABIN_ROOM];
    else if (!strcmp(what,"cabin_fire")) *got=cabin_config.levels[SOL_CABIN_FIRE];
    else if (!strcmp(what,"mask")) *got=sol_mask();
    else if (!strcmp(what,"channel")) *got=selected;
    else if (!strcmp(what,"level")) *got=c.level;
    else if (!strcmp(what,"tuning")) *got=c.tuning;
    else if (!strcmp(what,"shape")) *got=c.shape;
    else if (!strcmp(what,"step")) *got=c.step;
    else if (!strcmp(what,"depth")) *got=c.depth;
    else if (!strcmp(what,"seed")) *got=c.seed;
    else if (!strcmp(what,"slot")) *got=slot+1;
    else if (!strcmp(what,"user_count")) *got=user_count();
    else if (!strcmp(what,"restore")) *got=restore_on;
    else if (!strcmp(what,"dirty")) *got=dirty;
    else if (!strcmp(what,"delay")) *got=fx.delay;
    else if (!strcmp(what,"reverb")) *got=fx.reverb;
    else if (!strcmp(what,"noise")) *got=fx.noise;
    else if (!strcmp(what,"pan")) *got=fx.pan[selected];
    else if (!strcmp(what,"mode")) *got=fx.profile>>3;
    else if (!strcmp(what,"motion")) *got=fx.motion;
    else if (!strcmp(what,"speed")) *got=fx.speed;
    else if (!strcmp(what,"run_page")) *got=page==RUN_METERS;
    else if (!strcmp(what,"fx_page")) *got=page==FX_METERS;
    else if (!strcmp(what,"frames")) *got=run_stats.frames;
    else if (!strcmp(what,"blocks")) *got=active_blocks;
    else if (!strcmp(what,"nine_blocks")) *got=run_stats.nine;
    else if (!strcmp(what,"fx_blocks")) *got=run_stats.all_fx;
    else if (!strcmp(what,"timer_ended")) *got=run_stats.ended;
    else if (!strcmp(what,"info")) *got=page==DEVICE_INFO;
    else if (!strcmp(what,"prefs_locked")) *got=prefs_locked;
    else if (!strcmp(what,"metered")) *got=peak_ticks>0;
    else if (!strcmp(what,"session")) *got=fx.session;
    else if (!strcmp(what,"fade")) *got=fx.fade;
    else return 0;
    return 1;
}
#endif
