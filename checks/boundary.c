// SPDX-License-Identifier: MIT
/* Include the regular port doubles plus the real position dispatch wrappers. */
#define main regression_suite
#include "rig.c"
#undef main

struct zmk_position_state_changed { unsigned source, position; bool state; };
struct pos_event { zmk_event_t header; struct zmk_position_state_changed pos; };
struct zmk_listener { int marker; };
#define as_zmk_position_state_changed(e) (&((const struct pos_event *)(e))->pos)
#define DT_PROP_LEN(n,p) 1
#define cfg_excluded_positions {2}
int zmk_event_manager_raise(zmk_event_t *);
int zmk_event_manager_release(zmk_event_t *);
int zmk_event_manager_raise_at(zmk_event_t *, const struct zmk_listener *);
int zmk_event_manager_raise_after(zmk_event_t *, const struct zmk_listener *);
#include "../port/position.c"

static void entry(unsigned stream, int code, int value, bool sync) {
    struct zmk_input_processor_state ctx={stream};
    struct input_event e={code>=100?INPUT_EV_KEY:INPUT_EV_REL,code,value,sync}, copy=e;
    assert(taa_handle_input_event(NULL,&e,TAA_TARGET_LAYER,TAA_TIMEOUT_MS,&ctx)==0 && !memcmp(&e,&copy,sizeof e));
}

static void mixed(void) {
    const int codes[]={INPUT_REL_WHEEL,INPUT_REL_HWHEEL,27,100,104,105,INPUT_REL_Y};
    for(unsigned i=0;i<ARRAY_SIZE(codes);i++) for(int v=0;v<=1;v++) {
        int code=codes[i];
        restart();
        entry(3,INPUT_REL_X,1,false);
        entry(3,code,v,true);
        assert(session.phase==TAA_PHASE_ACTIVATION_PENDING && !session.collecting);
        if(code==100 || code==104) assert(!!session.held==!!v);
        taa_layer_work_cb(NULL);assert(visible);
        taa_begin_position_dispatch();taa_end_position_dispatch();
        clock_ms=10000;entry(3,INPUT_REL_X,0,true);taa_layer_work_cb(NULL);assert(!visible);
        restart();entry(3,code,v,true);taa_layer_work_cb(NULL);
        assert(visible==(code==INPUT_REL_Y && v));
        restart();entry(3,INPUT_REL_X,1,false);entry(4,code,0,true);
        clock_ms=10000;entry(3,INPUT_REL_X,0,true);taa_layer_work_cb(NULL);assert(!visible);
    }
    restart();entry(3,INPUT_REL_X,1,false);entry(3,27,42,false);
    clock_ms+=10000;entry(3,INPUT_REL_WHEEL,0,true);
    assert(session.phase==TAA_PHASE_ACTIVATION_PENDING && !session.collecting);
    clock_ms+=30000;taa_layer_work_cb(NULL);assert(!visible);
    restart();entry(3,INPUT_REL_X,1,false);
    taa_handle_sample((struct taa_sample){.what=TAA_SIGNAL_KEYCODE_PRESS});
    clock_ms+=50;entry(3,27,0,true);taa_layer_work_cb(NULL);assert(visible==!profile.delay);
    restart();entry(3,INPUT_REL_X,1,false);entry(3,INPUT_REL_WHEEL,1,true);
    taa_handle_sample((struct taa_sample){.what=TAA_SIGNAL_KEYCODE_PRESS});
    taa_layer_work_cb(NULL);assert(visible==!profile.delay);
    restart();enter();int64_t end=session.end;clock_ms++;entry(3,27,1,true);
    assert(session.end==end);
    printf("PASS mixed reports stream 3, zero sync, wheels, buttons, other, delay, guard %u\n",profile.delay);
}

static struct zmk_listener cursor={77};
static unsigned saved_layer, route, behavior_count;
static bool capture, nested_press, take_over;
static int route_event(zmk_event_t *e,unsigned path) {
    const struct zmk_position_state_changed *p=as_zmk_position_state_changed(e);
    assert(path==route);
    if(p->state) {
        if (capture) return -42;
        if (nested_press) {
            nested_press=false;
            assert(position_dispatches==1);
            capture=true;
            assert(__wrap_zmk_event_manager_raise(e)==-42);
            capture=false;
            assert(position_dispatches==1);
        }
        /* Preemption point before keymap.c takes the layer snapshot. */
        feed(INPUT_REL_X,48,true);taa_layer_work_cb(NULL);
        if(take_over) manual(NULL);
        saved_layer=visible;
    }
    behavior_count++;
    int r=__wrap_zmk_behavior_invoke_binding(&layout[saved_layer][p->position],
            (struct zmk_behavior_binding_event){p->position,saved_layer},p->state);
    if(!saved_layer && p->state) taa_handle_sample((struct taa_sample){.what=TAA_SIGNAL_KEYCODE_PRESS});
    return r;
}
int __real_zmk_event_manager_raise(zmk_event_t *e){return route_event(e,0);}
int __real_zmk_event_manager_release(zmk_event_t *e){return route_event(e,1);}
int __real_zmk_event_manager_raise_at(zmk_event_t *e,const struct zmk_listener *c){
    assert(c==&cursor);return route_event(e,2);
}
int __real_zmk_event_manager_raise_after(zmk_event_t *e,const struct zmk_listener *c){
    assert(c==&cursor);return route_event(e,3);
}
static int deliver(struct pos_event *e) {
    switch(route) {
    case 0:return __wrap_zmk_event_manager_raise(&e->header);
    case 1:return __wrap_zmk_event_manager_release(&e->header);
    case 2:return __wrap_zmk_event_manager_raise_at(&e->header,&cursor);
    default:return __wrap_zmk_event_manager_raise_after(&e->header,&cursor);
    }
}
int main(void) {
    if(!profile.distance) mixed();
    for(int i=1;i<=2;i++){
        layout[0][i]=(struct zmk_behavior_binding){0x7000d,"key"};
        layout[1][i]=(struct zmk_behavior_binding){1,"click"};
    }
    for(route=0;route<4;route++) for(int scenario=0;scenario<8;scenario++) {
        restart();result=0;behavior_count=0;
        struct pos_event e={.pos={route%2?1:255,scenario==3?2:1,true}};
        take_over=scenario==5;
        if(scenario==1)feed(INPUT_REL_X,48,true);
        if(scenario==2 || scenario==3)enter();
        if(scenario==4)manual(NULL);
        if(scenario==6) {
            capture=true;assert(deliver(&e)==-42);capture=false;
            assert(!position_dispatches);enter();
        }
        nested_press=!route && scenario==7;
        assert(!deliver(&e));assert(!position_dispatches);
        taa_layer_work_cb(NULL);
        bool click=scenario==3||scenario==4||scenario==5;
        if(!click) assert(visible==!profile.delay);
        e.pos.state=false;assert(!deliver(&e));
        int key=click?1:0x7000d;
        assert(behavior_count==2 && written==2 && output[0]==key && output[1]==-key);
        if(scenario==4||scenario==5)assert(visible && session.phase==TAA_PHASE_MONITORING);
        clock_ms+=50;feed(INPUT_REL_X,48,true);taa_layer_work_cb(NULL);assert(visible);
    }
    printf("PASS explicit interleave J/click, captured, nested, queued, manual, guard %u distance %u\n",profile.delay,profile.distance);
}
