/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
static int project_io(unsigned i,void *data,unsigned len,int write) {
    unsigned obj=OBJ_PROJECT+i;
    return write?!plat_store_save(obj,data,len):plat_store_load(obj,data,len)==(int)len;
}
static void variant_take(SolVariant *v) {
    v->scene=scene; v->fx=fx; v->cabin=cabin_config; v->landscape=landscape;
    v->mood=mood; v->automatic=auto_mood; v->tones=cabin_tone_level;
}
static void variant_apply(const SolVariant *v) {
    scene=v->scene; fx=v->fx; cabin_config=v->cabin; landscape=v->landscape;
    mood=v->mood; auto_mood=v->automatic; cabin_tone_level=v->tones;
    undo_ready=gesture=0;
    publish_scene(1);
    drum_publish();
    key_publish();
}
static void project_capture(void) {
    SolProjectState *s=&project.s;
    variant_take(&s->current);
    s->magic=PR_MAGIC; s->size=sizeof project;
    s->bpm=timeline.bpm;
    memcpy(s->lane,timeline.lane,sizeof s->lane);
    if (!resume_pending) {
        memcpy(s->clock,clocks,sizeof clocks);
        memcpy(s->beat,drums.clock,sizeof drums.clock);
    }
    s->rhythm=rhythm; s->rack=rack_plans[rack_index];
    s->scale=key_scale; s->octave=key_octave; s->degree=last_degree;
    s->reference=528; s->level=key_level; s->timbre=keyboard.timbre;
    s->sine=key_sine; s->attack=key_attack; s->release=key_release;
}
static void project_apply(void) {
    SolProjectState *s=&project.s;
    notes_saved=0;
    if (composing) {
        if (s->mode<PR_COMPOSER) { composing=0; page=MIXER; }
        else composer_enter(plat_keys());
    }
    timeline.bpm=s->bpm;
    memcpy(timeline.lane,s->lane,sizeof s->lane);
    rhythm=s->rhythm;
    unsigned next=rack_index^1u;
    SolRackPlan *r=&rack_plans[next];
    memset(r,0,sizeof *r);
    for (unsigned i=0;i<SOL_BUS_COUNT;i++) for (unsigned j=0;j<RACK_SLOTS;j++) {
        SolInsert x=s->rack.slot[i][j];
        sol_rack_edit(r,i,j,x.type,x.mix,x.amount,x.bypass);
    }
    rack_index=next; rack_preview=-1;
    key_scale=s->scale; key_octave=s->octave; last_degree=s->degree;
    key_level=s->level; keyboard.timbre=s->timbre;
    key_sine=s->sine; key_attack=s->attack; key_release=s->release;
    key_clear();
    variant_apply(&s->current);
    resume_pending=1;
}
/* Probe both copies without changing the editable state. Unknown formats
   are read-only. A missing header may be an interrupted first write. */
static void project_store(int save) {
    unsigned first=2*project_slot,best=first,gen=0;
    for (unsigned i=first;i<first+2;i++) {
        int n=plat_store_size(OBJ_PROJECT+i*PR_BLOCKS);
        if (n<=0) continue;
        if (n!=PR_BLOCK || plat_store_load(OBJ_PROJECT+i*PR_BLOCKS,&work.scratch,PR_BLOCK)!=PR_BLOCK ||
            work.scratch.s.magic!=PR_MAGIC || work.scratch.s.size!=sizeof work.scratch) {
            app_say("UNKNOWN FORMAT",""); return;
        }
        if (sol_project_io(&work.scratch,i,0,project_io) && work.scratch.s.generation>gen) {
            gen=work.scratch.s.generation; best=i;
        }
    }
    if (!save) {
        if (!gen || !sol_project_io(&work.scratch,best,0,project_io)) { app_say("NO VALID PROJECT",""); return; }
        project=work.scratch;
        project_apply();
        app_say("PROJECT LOADED","");
        return;
    }
    if (gen && !confirmed(REPLACE)) return;
    if (gen==UINT32_MAX) { app_say("BANK FULL",""); return; }
    project_capture();
    unsigned old=project.s.generation;
    project.s.generation=gen+1;
    project.s.checksum=sol_project_sum(&project);
    unsigned dest=gen?best^1u:first;
    if (!sol_project_ok(&project) || !sol_project_io(&project,dest,1,project_io) ||
        !sol_project_io(&work.scratch,dest,0,project_io) || work.scratch.s.generation!=gen+1) {
        project.s.generation=old;
        app_say("SAVE FAILED",""); return;
    }
    app_say("PROJECT SAVED","");
}
static void project_event(unsigned kind,unsigned index,unsigned value) {
    if (!logging) return;
    redraw=1;
    SolEvent e={plat_ms()-project_start,kind,index,value,0};
    if (!sol_append(&work.scratch,e)) {
        project_run=evolve=0;
        logging=0;
        if (playing) play_toggle(1);
        app_say("FULL - OLD TAKE KEPT","");
    }
}
static void project_replay(SolEvent e) {
    if (e.kind==PR_CC) {
        if (e.index<9) scene.ch[e.index].level=e.value;
        else scene.ch[e.index-9].depth=e.value;
        publish_scene(e.index>=9);
    } else if (e.kind==PR_SCENE) variant_apply(&project.s.variant[e.index]);
    else if (e.kind==PR_NOTE) {
        if (e.value) sol_key_down_limited(&keyboard,e.index,key_scale,key_octave,pressure>=4?2:SOL_POLYPHONY);
        else sol_key_up(&keyboard,e.index);
        key_publish();
    } else {
        if (e.kind==PR_MACRO) mood.macro[e.index]=e.value;
        else sol_generate(&mood,e.value);
        mood_publish();
    }
}
static void project_stop(void) {
    if (logging && work.scratch.s.count) {
        project.s.origin=work.scratch.s.origin;
        project.s.count=work.scratch.s.count;
        project.s.duration=plat_ms()-project_start;
        memcpy(project.event,work.scratch.event,sizeof project.event);
        project.s.mode=PR_SESSION;
        app_say("TAKE IN RAM","");
    }
    if (project.s.mode<PR_COMPOSER) {
        project.s.evolving=evolve;
        project.s.elapsed=plat_ms()-last_evolve;
    }
    logging=evolve=project_run=0;
    if (playing) play_toggle(1);
    redraw=1;
}
static void project_next(void) {
    SolProjectState *s=&project.s;
    while (arrange_at<4 && !(s->used>>arrange_at&1)) arrange_at++;
    if (arrange_at==4) {
        if (s->mode!=PR_INFINITE) { project_stop(); return; }
        arrange_at=0;
        while (arrange_at<4 && !(s->used>>arrange_at&1)) arrange_at++;
    }
    if (arrange_at<4) variant_apply(&s->variant[arrange_at++]);
}
static void project_start_run(unsigned record) {
    SolProjectState *s=&project.s;
    if (s->mode>=PR_COMPOSER) {
        if (record) { app_say("USE LIVE FOR REC",""); return; }
        composer_enter(plat_keys());
        play_toggle(0);
        return;
    }
    if (!record && ((s->mode==PR_SESSION && !s->count) ||
        ((s->mode==PR_SONG || s->mode==PR_INFINITE) && !s->used))) {
        app_say("EMPTY ARRANGEMENT",""); return;
    }
    logging=record; project_run=1; arrange_at=replay_at=0;
    project_start=plat_ms();
    if (record) {
        evolve=0;
        memset(&work.scratch,0,sizeof work.scratch);
        variant_take(&work.scratch.s.origin);
    } else if (s->mode==PR_SESSION) variant_apply(&s->origin);
    else if (s->mode!=PR_LIVE) project_next();
    evolve=!record && s->mode==PR_LIVE && s->evolving;
    last_evolve=project_start-(evolve?s->elapsed:0);
    if (record || s->mode!=PR_LIVE) resume_pending=0;
    key_mask=plat_keys();
    play_toggle(1);
    redraw=1;
}
static void project_input(unsigned hit,unsigned keys,unsigned down,int bank_delta,int select,
                          int a,int b,int c,int d) {
    SolProjectState *s=&project.s;
    if (hit) redraw=1;
    if (hit&(1u<<B_GLO)) {
        linked=!linked;
        if (!linked) traffic_left=0;
    }
    if (playing || project_run) {
        if (!playing || (hit&(1u<<B_PLAY)) || (logging && (hit&(1u<<B_REC)))) {
            project_stop(); return;
        }
        if (!project_run) {
            if (hit&(1u<<B_HOME)) page=MOOD_PAGE;
            return;
        }
        unsigned elapsed=plat_ms()-project_start;
        if (!logging && s->mode==PR_SESSION) {
            while (replay_at<s->count && project.event[replay_at].ms<=elapsed)
                project_replay(project.event[replay_at++]);
            if (elapsed>=s->duration) project_stop();
            return;
        }
        if (!logging && s->mode!=PR_LIVE) {
            if (elapsed>=s->seconds*1000u) { project_start+=s->seconds*1000u; project_next(); }
            return;
        }
        if (hit&(1u<<B_ARP)) { evolve^=1; last_evolve=plat_ms(); }
        if (evolve && plat_ms()-last_evolve>=30000u-250u*mood.macro[3]) {
            project_event(PR_GENERATE,0,1);
            if (!playing) return;
            mood_generate(1);
        }
        int delta[]={a,b,c,d};
        for (unsigned i=0;i<4;i++) if (delta[i]) {
            mood.macro[i]=sol_limit(mood.macro[i]+delta[i],0,100);
            project_event(PR_MACRO,i,mood.macro[i]);
            mood_publish();
        }
        if (select) {
            variant_slot=sol_limit((int)variant_slot+select,0,3);
            if (s->used>>variant_slot&1) {
                project_event(PR_SCENE,variant_slot,0);
                variant_apply(&s->variant[variant_slot]);
            }
        }
        for (unsigned i=0;i<NKEYS;i++) if ((key_mask^keys)&(1u<<i))
            project_event(PR_NOTE,i,keys>>i&1);
        key_scan(keys);
        return;
    }
    if (hit&(1u<<B_HOME)) { page=MOOD_PAGE; return; }
    project_slot=sol_limit((int)project_slot+bank_delta,0,PR_BANK-1);
    variant_slot=sol_limit((int)variant_slot+select,0,3);
    unsigned mode=a?sol_limit((int)(s->mode==PR_SCORE?PR_COMPOSER:s->mode)+a,0,PR_COMPOSER):s->mode;
    if (s->mode==PR_SCORE && mode==PR_COMPOSER) mode=PR_SCORE;
    if ((s->mode>=PR_COMPOSER)!=(mode>=PR_COMPOSER)) s->muted=s->soloed=0;
    s->mode=mode;
    s->seconds=sol_limit((int)s->seconds+b,1,120);
    if (hit&(1u<<B_EDIT)) {
        for (unsigned i=0;i<s->count;i++)
            if (project.event[i].kind==PR_SCENE && project.event[i].index==variant_slot) {
                app_say("SCENE USED IN TAKE",""); return;
            }
        variant_take(&s->variant[variant_slot]);
        s->used|=1u<<variant_slot;
        app_say("SCENE IN RAM","");
    }
    for (unsigned i=0;i<4;i++) if (down&(1u<<i) && (s->used>>i&1)) {
        variant_slot=i; variant_apply(&s->variant[i]);
    }
    if (hit==(1u<<B_SAVE) && plat_buttons()==hit) project_store(1);
    else if (hit==(1u<<B_SEL)) project_store(0);
    else if (hit==1u<<B_PLAY || hit==1u<<B_REC) project_start_run(hit==1u<<B_REC);
}
static void draw_project(unsigned buttons) {
    static const char *const modes[]={"LIVE","SONG","SESSION","INFINITE","COMPOSER","COMPOSER+"};
    char buf[12];
    unsigned count=logging?work.scratch.s.count:project.s.count;
    sol_lights(buttons|(logging<<B_REC),project.s.used,0,0,1);
    cv_begin(240,136,SOL_BG);
    sol_title(project_slot?"PROJECT 2":"PROJECT 1",logging?"RECORDING":modes[project.s.mode]);
    unsigned focus=project_run && arrange_at?arrange_at-1:variant_slot;
    for (unsigned i=0;i<4;i++) {
        int x=8+i*57;
        unsigned active=project.s.used>>i&1;
        cv_rect(x,32,53,32,active?SOL_MINT:SOL_TILE);
        cv_text(x+22,40,&FONT_B,sol_num(i+1,buf+12),active?SOL_BG:SOL_INK);
        if (i==focus) cv_rect(x,67,53,3,SOL_INK);
    }
    int x=cv_text(8,80,&FONT_XS,"EVENTS",SOL_DIM);
    x=cv_text(x+7,80,&FONT_XS,sol_num(count,buf+12),SOL_INK);
    cv_text(x+2,80,&FONT_XS,"/ 1024",SOL_DIM);
    sol_right(205,80,&FONT_XS,sol_num(project.s.seconds,buf+12),SOL_INK);
    sol_right(232,80,&FONT_XS,"SEC",SOL_DIM);
    cv_rect(8,98,224,3,SOL_TILE);
    if (count) cv_rect(8,98,(224*count+1023)/1024,3,SOL_MINT);
    cv_text(8,111,&FONT_XS,playing?
        project_run?logging || project.s.mode==PR_LIVE?"K1-K4  MOOD     ARP  EVOLVE":"ARRANGEMENT PLAYBACK":
        "STOP TO EDIT PROJECT":"K1  MODE    K2  SECONDS    REC  TAKE",SOL_MINT);
    sol_blit(0,40);
    cv_begin(240,64,SOL_BG);
    if (playing) {
        if (logging || (project_run && project.s.mode==PR_LIVE))
            cv_text(8,8,&FONT_XS,"SELECT  SCENE",SOL_DIM);
        sol_footer(logging?"REC  END TAKE      PLAY  STOP":"PLAY  STOP");
    } else {
        cv_text(8,0,&FONT_XS,"PRESET  PROJECT     SELECT  SCENE",SOL_DIM);
        cv_text(8,18,&FONT_XS,"EDIT  SET SCENE     KEYS 1-4  RECALL",SOL_DIM);
        sol_footer("SEL  LOAD      SAVE  WRITE      HOME  BACK");
    }
    sol_blit(0,176);
}
