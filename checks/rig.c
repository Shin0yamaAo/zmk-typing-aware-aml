// SPDX-License-Identifier: MIT
#define _GNU_SOURCE
#include <pthread.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "model.h"

/* Test doubles: no kernel headers or ZMK code are required here. */
#define DT_NUM_INST_STATUS_OKAY(...) 1
#define DT_PROP(node,field) cfg_##field
#define DT_NODE_HAS_PROP(...) 0
#define IS_ENABLED(x) 0
#define BUILD_ASSERT _Static_assert
#define ZMK_KEYMAP_LEN 3
#define ZMK_KEYMAP_LAYERS_LEN 3
#define cfg_layer 1
#define cfg_start_counts 48
#define cfg_timeout_ms 30000
#define cfg_guard_ms 50
#define cfg_window_ms 100
#define cfg_exit_alpha 1
#define cfg_exit_language 1
#define cfg_exit_arrows 1
#define cfg_exit_number_row 1
#define cfg_exit_keypad 1
#define BIT(i) (1u<<(i))
#define MAX(x,y) ((x)>(y)?(x):(y))
#define K_MUTEX_DEFINE(id) pthread_mutex_t id = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP
#define k_mutex_lock(m,t) pthread_mutex_lock(m)
#define k_mutex_unlock pthread_mutex_unlock
#define K_WORK_DELAYABLE_DEFINE(id,fn) int id __attribute__((unused))
#define K_NO_WAIT 0
#define K_MSEC(n) (n)
#define k_work_reschedule(w,d) (due=clock_ms+(d))
#define k_uptime_get() clock_ms
#define ZMK_LISTENER(...)
#define ZMK_SUBSCRIPTION(...)
#define ZMK_EV_EVENT_BUBBLE 0
#define ZMK_INPUT_PROC_CONTINUE 0
#define DEVICE_DT_DEFINE(...)
#define DEVICE_DT_GET(...) (&key_driver)
enum { INPUT_EV_REL, INPUT_EV_KEY, INPUT_REL_X, INPUT_REL_Y, INPUT_REL_WHEEL,
       INPUT_REL_HWHEEL, INPUT_BTN_0=100, INPUT_BTN_4=104 };
struct device { int unused; } key_driver;
struct input_event { int type, code, value, sync; };
struct zmk_input_processor_state { uint8_t input_device_index; };
struct zmk_input_processor_driver_api { int (*handle_event)(); };
struct k_work { int unused; };
struct zmk_behavior_binding { uint32_t param1; const char *behavior_dev; };
struct zmk_behavior_binding_event { unsigned position, layer; };
struct zmk_layer_state_changed { unsigned layer; bool state; };
struct zmk_keycode_state_changed { bool state; };
typedef struct {struct zmk_layer_state_changed *edge; struct zmk_keycode_state_changed *key;} zmk_event_t;
#define as_zmk_layer_state_changed(x) ((x)->edge)
#define as_zmk_keycode_state_changed(x) ((x)->key)
typedef uint8_t zmk_keymap_layer_id_t;
static int64_t clock_ms, due;
static bool visible, reenter;
static struct zmk_behavior_binding layout[3][3];
static uint8_t explicit;
static struct {struct {uint8_t modifiers;} body;} report;
#define zmk_hid_get_keyboard_report() (&report)
#define zmk_hid_get_explicit_mods() explicit
#define zmk_behavior_get_binding(n) (!strcmp(n,"key") ? &key_driver : NULL)
#define zmk_keymap_get_layer_binding_at_idx(l,p) (&layout[l][p])
static bool zmk_keymap_layer_active(uint8_t id){return visible;}
int zmk_keymap_layer_activate(uint8_t);
int zmk_keymap_layer_deactivate(uint8_t);
int zmk_behavior_invoke_binding(const struct zmk_behavior_binding *,
                                struct zmk_behavior_binding_event,bool);
#include "../port/listener.c"
#include "../port/controller.c"

static int output[16], written;
static void send(unsigned position,bool down);
int __real_zmk_behavior_invoke_binding(const struct zmk_behavior_binding *b,
                                      struct zmk_behavior_binding_event pos, bool down) {
    output[written++] = (down ? 1 : -1) * (int)b->param1;
    if (down && reenter) {
        reenter = false;
        send(1,true);
    }
    return 0;
}
int __real_zmk_keymap_layer_activate(uint8_t id) {
    visible = true;
    return 0;
}
int zmk_keymap_layer_deactivate(uint8_t id) {
    visible = false;
    struct zmk_layer_state_changed off={id,false};
    return guard_event(&(zmk_event_t){.edge=&off});
}
static void send(unsigned position,bool down) {
    unsigned l = visible && layout[1][position].behavior_dev;
    __wrap_zmk_behavior_invoke_binding(&layout[l][position],
        (struct zmk_behavior_binding_event){position,l},down);
}
static void feed(int axis,int v,bool last) {
    struct input_event e={axis>=100?INPUT_EV_KEY:INPUT_EV_REL,axis,v,last}, save=e;
    assert(!observer.handle_event(NULL,&e,0,0,NULL));
    assert(memcmp(&save,&e,sizeof e)==0);
}
static void restart(void) {
    session=(struct tracker){0};
    visible=false;
    written=0;
    clock_ms=100;
}
static void enter(void) {
    feed(INPUT_REL_X,48,true);
    assert(due==clock_ms);
    wake(NULL);
    assert(visible && session.phase==LEASE);
}
static void *manual(void *unused) {
    __wrap_zmk_keymap_layer_activate(1);
    return NULL;
}
int main(void) {
    for(int x=-50;x<=50;x++) for(int y=-50;y<=50;y++) {
        restart();
        feed(INPUT_REL_Y,y,false);
        assert(session.phase==SEARCH);
        feed(INPUT_REL_X,x,true);
        wake(NULL);
        assert(visible==(x*x+y*y>=48*48));
    }
    restart();
    feed(INPUT_REL_X,47,true);
    clock_ms+=100;
    feed(INPUT_REL_X,1,true);
    assert(session.phase==SEARCH);
    clock_ms+=99;
    feed(INPUT_REL_X,-49,true);
    assert(session.phase==REQUEST);
    puts("PASS 10201 signed vectors, unchanged reports, fixed window boundaries");
    layout[0][0]=(struct zmk_behavior_binding){0x70004,"key"};
    layout[0][1]=(struct zmk_behavior_binding){0x7000d,"key"};
    layout[1][1]=(struct zmk_behavior_binding){1,"button"};
    send(0,true);
    wake(NULL);
    assert(!visible);
    clock_ms+=49;
    feed(INPUT_REL_Y,99,true);
    assert(session.phase==SEARCH);
    ++clock_ms;
    enter();
    written=0;
    reenter=true;
    send(0,true);
    send(1,false);
    send(0,false);
    assert(written==4 && output[0]==0x70004 && output[1]==0x7000d &&
           output[2]==-0x7000d && output[3]==-0x70004);
    puts("PASS queued activation cancelled, 49/50 ms guard, transparent A and nested J");
    restart();enter();
    send(1,true);
    assert(visible && output[0]==1);
    struct zmk_behavior_binding copy=layout[0][0];
    __wrap_zmk_behavior_invoke_binding(&copy,(struct zmk_behavior_binding_event){0},true);
    assert(visible);
    report.body.modifiers=4;send(0,true);assert(visible);report.body.modifiers=0;
    explicit=1;send(0,true);assert(visible);explicit=0;
    layout[2][2]=(struct zmk_behavior_binding){0x70059,"key"};
    __wrap_zmk_behavior_invoke_binding(&layout[2][2],(struct zmk_behavior_binding_event){2,2},true);
    assert(!visible && output[4]==0x70059);
    puts("PASS mouse override, synthetic same-code copy, held modifiers, higher layer keypad");
    for(unsigned u=0;u<256;u++) for(unsigned m=0;m<256;m++) {
        bool expected=(((u>=4&&u<=29)||(u>=79&&u<=82))&&!(m&0xdd)) ||
          (((u>=30&&u<=39)||(u>=89&&u<=98)||(u>=144&&u<=148))&&!m);
        assert(taa_qualifies(&profile,0x70000+u,m)==expected);
        assert(taa_qualifies(&profile,(m<<24)|0x70000|u,0)==expected);
        assert(!taa_qualifies(&profile,0xc0000+u,m));
    }
    struct options alt={.extra=(uint32_t[]){0x70033,0x70038},.length=2};
    assert(taa_qualifies(&alt,0x70033,0)&&!taa_qualifies(&alt,0x70033,2)&&!taa_qualifies(&alt,0x70004,0));
    puts("PASS 65536 usage/modifier pairs each for held, encoded, consumer page and optional symbols");
    for(unsigned code=0x70090;code<=0x70094;code++) {
        struct options disabled=profile;
        disabled.accept[LANGUAGE]=false;
        disabled.extra=&code;
        disabled.length=1;
        assert(!taa_qualifies(&disabled,code,0));
        layout[0][2]=(struct zmk_behavior_binding){code,"key"};
        restart();enter();
        struct zmk_behavior_binding nested=layout[0][2];
        /* Indirect tap or macro with identical position and code, then a combo. */
        __wrap_zmk_behavior_invoke_binding(&nested,(struct zmk_behavior_binding_event){2,0},true);
        __wrap_zmk_behavior_invoke_binding(&nested,(struct zmk_behavior_binding_event){3,0},true);
        explicit=2;send(2,true);explicit=0;
        assert(visible);
        written=0;reenter=true;
        send(2,true);send(1,false);send(2,false);
        assert(!visible && written==4 && output[0]==(int)code && output[1]==0x7000d &&
               output[2]==-0x7000d && output[3]==-(int)code);
        restart();manual(NULL);send(2,true);send(2,false);assert(visible && written==2);
        restart();enter();
        layout[2][2]=nested;
        __wrap_zmk_behavior_invoke_binding(&layout[2][2],(struct zmk_behavior_binding_event){2,2},true);
        assert(!visible && written==1 && output[0]==(int)code);
    }
    puts("PASS LANG1-5 direct, nested J, higher layer, manual, indirect exclusion, group before extras");
    restart();
    feed(INPUT_REL_HWHEEL,7,true);feed(100,1,true);feed(100,0,true);wake(NULL);assert(!visible);
    enter();
    for(int i=0;i<3;i++) {
        clock_ms+=29999;feed(INPUT_REL_Y+i,-1,true);clock_ms++;wake(NULL);assert(visible);
    }
    feed(100,1,true);feed(104,1,true);clock_ms+=40000;wake(NULL);assert(visible);
    feed(100,0,true);clock_ms+=40000;wake(NULL);assert(visible);
    feed(104,0,true);assert(due==clock_ms+30000);
    clock_ms+=29999;wake(NULL);assert(visible);clock_ms++;wake(NULL);assert(!visible);
    puts("PASS wheel/button cannot start, XY/wheels renew, two-button hold, last release and stale alarms");
    restart();enter();feed(100,1,true);send(0,true);assert(!visible);
    feed(100,0,true);wake(NULL);assert(!visible);
    restart();guard_event(&(zmk_event_t){.key=&(struct zmk_keycode_state_changed){true}});
    feed(INPUT_REL_X,999,true);wake(NULL);assert(!visible);
    clock_ms+=50;enter();clock_ms+=29999;feed(INPUT_REL_X,1,true);
    clock_ms++;wake(NULL);assert(visible);zmk_keymap_layer_deactivate(1);
    assert(session.phase==SEARCH);manual(NULL);clock_ms+=40000;wake(NULL);assert(visible);
    puts("PASS typing during drag, guard from key event, X renewal, external off and manual re-entry");
    restart();manual(NULL);feed(INPUT_REL_Y,70,true);send(0,true);wake(NULL);assert(visible);
    for(int i=0;i<500;i++) {
        restart();enter();clock_ms+=30000;
        pthread_t thread;
        assert(!pthread_create(&thread,NULL,manual,NULL));
        if(i%2) wake(NULL); else send(0,true);
        pthread_join(thread,NULL);
        assert(visible && session.phase==SEARCH);
    }
    puts("PASS manual layer first, 500 concurrent takeovers against expiry or typing");
}
