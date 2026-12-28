/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
/* The first 64 bytes remain a v1 STATE. Bytes 64..83 store scene extensions.
   The platform CRC and A/B copy policy protect the whole bank. */
enum { N_USER=32, N_FACTORY=32, RECORD_BYTES=84 };
typedef struct {
    uint8_t tag[4], last, reserved[3], records[N_USER][RECORD_BYTES];
} SolBank;
_Static_assert(sizeof(SolBank)==2696 && sizeof(SolBank)<=PLAT_STORE_MAX,"bank layout");
static SolBank bank;
unsigned bt_auto;
static unsigned saved_midi,saved_restore,saved_auto;
static unsigned slot, restore_on, midi_on, bank_locked, prefs_locked;


static void clear_bank(void) {
    bank=(SolBank){.tag={'S','L','B',2}};
}

static int read_record(const uint8_t *r,SolScene *dst) {
    unsigned cmd,id;
    return sol_decode(r,SOL_SIZE,&cmd,&id,dst) && cmd==SOL_STATE;
}

static unsigned user_count(void) {
    unsigned n=0;
    for (unsigned i=0;i<N_USER;i++) n+=bank.records[i][0]!=0;
    return n;
}

static const char *const profile_names[]={"CLASSIC","DRONE","EVOLVE","RANDOM"};

/* Read-only parameter examples, followed by a nine-layer load test. */
static void factory_scene(unsigned index,SolScene *dst,SolFx *f) {
    unsigned tone=index%9, group=index/9;
    *dst=sol_default();
    *f=sol_flat();
    f->profile=SOL_CLASSIC+8*group;
    dst->ch[4].on=0;
    dst->ch[tone]=(SolChannel){1,0,100,group>=2?10:0,3-group,0,1+index};
    if (group) {
        f->reverb=15+tone*5;
        f->decay=55;
    }
    if (group>=2) {
        f->motion=45+tone*5;
        f->speed=15+tone*7;
        f->delay=20;
    }
    if (index==N_FACTORY-1) {
        dst->duration=3;
        for (unsigned i=0;i<9;i++) dst->ch[i]=(SolChannel){1,0,100,100,0,0,100+i};
        f->motion=f->speed=f->delay=f->feedback=f->reverb=f->decay=100;
        f->noise=10;
    }
}

static int record_ok(const uint8_t *r) {
    if (!r[0]) {
        for (unsigned i=1;i<RECORD_BYTES;i++) if (r[i]) return 0;
        return 1;
    }
    SolScene test;
    SolFx f;
    memcpy(&f,r+SOL_SIZE,sizeof f);
    if (!f.profile) {
        for (unsigned i=SOL_SIZE;i<RECORD_BYTES;i++) if (r[i]) return 0;
    } else if (!sol_fx_valid(&f)) return 0;
    return read_record(r,&test);
}

static int valid_bank(void) {
    if (memcmp(bank.tag,"SLB\2",4) || bank.last>=N_USER ||
        bank.reserved[0] || bank.reserved[1] || bank.reserved[2]) return 0;
    for (unsigned i=0;i<N_USER;i++) if (!record_ok(bank.records[i])) return 0;
    return 1;
}

static int load_slot(void) {
    if (slot>=N_USER) {
        factory_scene(slot-N_USER,&scene,&fx);
    } else {
        const uint8_t *r=bank.records[slot];
        SolFx next;
        memcpy(&next,r+SOL_SIZE,sizeof next);
        if (!next.profile) next=sol_flat();
        if (!sol_fx_valid(&next) || !read_record(r,&scene)) return 0;
        fx=next;
    }
    return 1;
}

static void load_store(void) {
    uint8_t pref[7];
    bt_auto=0;
    restore_on=midi_on=1;
    int pref_size=plat_store_size(OBJ_PREFS);
    prefs_locked=!sol_flash_allowed || pref_size>=0;
    if (sol_flash_allowed && (pref_size==6 || pref_size==7) &&
        plat_store_load(OBJ_PREFS,pref,sizeof pref)==pref_size &&
        ((pref_size==6 && !memcmp(pref,"SLP1",4)) ||
         (pref_size==7 && !memcmp(pref,"SLP2",4) && pref[6]<=1)) &&
        pref[4]<=1 && pref[5]<=1) {
        prefs_locked=0;
        restore_on=pref[4]; midi_on=pref[5];
        if (pref_size==7) bt_auto=pref[6];
    }
    saved_restore=restore_on; saved_midi=midi_on; saved_auto=bt_auto;
    scene=sol_default();
    fx=sol_flat();
    slot=0;
    bank_locked=!sol_flash_allowed;
    clear_bank();
    int n=plat_store_size(OBJ_SETTINGS);
    if (n>0 && ((unsigned)n>sizeof bank || plat_store_load(OBJ_SETTINGS,&bank,sizeof bank)!=n)) {
        bank_locked=1; clear_bank(); return;
    }
    if (n<0) { clear_bank(); return; }
    if (n==SOL_SIZE) {
        uint8_t old[SOL_SIZE];
        memcpy(old,&bank,sizeof old);
        clear_bank();
        SolScene check;
        if (read_record(old,&check)) memcpy(bank.records[0],old,sizeof old);
        else bank_locked=1;
    } else if (n!=sizeof bank || !valid_bank()) {
        /* Do not overwrite unknown or newer storage with an empty bank. */
        bank_locked=1;
        clear_bank();
    }
    if (restore_on) { slot=bank.last; load_slot(); }
}

/* The BT and Global pages commit independent changes to the same A/B pair.
   Keep the six-byte legacy format whenever auto-connect is disabled. */
static void save_prefs(int audio) {
    if (playing) { app_say("STOP TO SAVE",""); return; }
    if (prefs_locked) { app_say("PREFS READ ONLY",""); return; }
    unsigned on=audio?bt_auto:saved_auto;
    uint8_t pref[]={'S','L','P',on?'2':'1',audio?saved_restore:restore_on,audio?saved_midi:midi_on,on};
    if (plat_store_save(OBJ_PREFS,pref,on?7:6)) { app_say("SAVE FAILED",""); return; }
    saved_restore=pref[4]; saved_midi=pref[5]; saved_auto=on;
    app_say(audio?"BT PREFERENCE SAVED":"PREFERENCES SAVED","");
}

static int write_slot(void) {
    if (slot>=N_USER || bank_locked) return 0;
    uint8_t old[RECORD_BYTES], prev=bank.last, *r=bank.records[slot];
    memcpy(old,r,sizeof old);
    if (!sol_encode(r,SOL_STATE,0,&scene)) return 0;
    memcpy(r+SOL_SIZE,&fx,sizeof fx);
    bank.last=slot;
    if (!plat_store_save(OBJ_SETTINGS,&bank,sizeof bank)) return 1;
    memcpy(r,old,sizeof old);
    bank.last=prev;
    return 0;
}
