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
#define DT_NODE_HAS_PROP(...) 1
#define DT_FOREACH_PROP_ELEM(...)
#define ARRAY_SIZE(a) (sizeof(a)/sizeof((a)[0]))
#define cfg_exit_extra_keycodes {0x70033,0x70090}
#define IS_ENABLED(x) 0
#define BUILD_ASSERT _Static_assert
#define ZMK_KEYMAP_LEN 3
#define ZMK_KEYMAP_LAYERS_LEN 3
#ifndef cfg_extend_on_mouse_layer_key
#define cfg_extend_on_mouse_layer_key 1
#endif
#define TAA_TARGET_LAYER 1
#define TAA_POSITION_COUNT ZMK_KEYMAP_LEN
#ifndef TAA_EXIT_MODE_KEYCODE
#define TAA_EXIT_MODE_KEYCODE 1
#endif
#ifndef TAA_TIMEOUT_MS
#define TAA_TIMEOUT_MS 30000
#endif
#ifndef cfg_drag_hold
#define cfg_drag_hold 1
#endif
#ifndef scope
#define scope 0
#endif
#define DT_ENUM_IDX(n,p) scope
#define DT_PROP_LEN_OR(n,p,d) 2
#ifndef cfg_motion_threshold_counts
#define cfg_motion_threshold_counts 48
#endif
#ifndef cfg_key_press_guard_ms
#define cfg_key_press_guard_ms 50
#endif
#define cfg_motion_window_ms 100
#define cfg_exit_alpha 1
#ifndef cfg_exit_language
#define cfg_exit_language 1
#endif
#ifndef cfg_exit_language_indirect
#define cfg_exit_language_indirect 1
#endif
#define cfg_exit_arrows 1
#define cfg_exit_number_row 1
#define cfg_exit_keypad_digits 1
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
#define DEVICE_DT_GET_OR_NULL(...) (&none_driver)
#define DEVICE_DT_GET(...) (&key_driver)
enum { INPUT_EV_REL, INPUT_EV_KEY, INPUT_REL_X, INPUT_REL_Y, INPUT_REL_WHEEL,
       INPUT_REL_HWHEEL, INPUT_BTN_0=100, INPUT_BTN_4=104 };
struct device { int unused; } key_driver, none_driver, other_driver;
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
#define zmk_behavior_get_binding(n) (!strcmp(n,"key") ? &key_driver : !strcmp(n,"none") ? &none_driver : &other_driver)
#define zmk_keymap_get_layer_binding_at_idx(l,p) (&layout[l][p])
static bool zmk_keymap_layer_active(uint8_t id){return visible;}
int zmk_keymap_layer_activate(uint8_t);
int zmk_keymap_layer_deactivate(uint8_t);
int zmk_behavior_invoke_binding(const struct zmk_behavior_binding *,
                                struct zmk_behavior_binding_event,bool);
#include "../port/listener.c"
#include "../port/controller.c"

static int output[16], written, result, nested;
static void during_call(void);
static void send(unsigned position,bool down);
int __real_zmk_behavior_invoke_binding(const struct zmk_behavior_binding *b,
                                      struct zmk_behavior_binding_event pos, bool down) {
    output[written++] = (down ? 1 : -1) * (int)b->param1;
    if (nested) during_call();
    if (down && reenter) {
        reenter = false;
        send(1,true);
    }
    return result;
}
int __real_zmk_keymap_layer_activate(uint8_t id) {
    visible = true;
    return 0;
}
int zmk_keymap_layer_deactivate(uint8_t id) {
    visible = false;
    struct zmk_layer_state_changed off={id,false};
    return taa_handle_state_changed(&(zmk_event_t){.edge=&off});
}
static void send(unsigned position,bool down) {
    unsigned l = visible && layout[1][position].behavior_dev;
    __wrap_zmk_behavior_invoke_binding(&layout[l][position],
        (struct zmk_behavior_binding_event){position,l},down);
}
static void feed(int axis,int v,bool last) {
    struct input_event e={axis>=100?INPUT_EV_KEY:INPUT_EV_REL,axis,v,last}, save=e;
    assert(!observer.handle_event(NULL,&e,TAA_TARGET_LAYER,TAA_TIMEOUT_MS,NULL));
    assert(memcmp(&save,&e,sizeof e)==0);
}
static void restart(void) {
    session=(struct taa_tracker){0};
    visible=false;
    written=0;
    clock_ms=100;
}
static void enter(void) {
    feed(INPUT_REL_X,48,true);
    assert(due==clock_ms);
    taa_layer_work_cb(NULL);
    assert(visible && session.phase==TAA_PHASE_AUTO_OWNED);
}
static void *manual(void *unused) {
    __wrap_zmk_keymap_layer_activate(1);
    return NULL;
}
static int dispatch_at(unsigned layer, bool down) {
    return __wrap_zmk_behavior_invoke_binding(&layout[layer][2],
        (struct zmk_behavior_binding_event){2,layer},down);
}

static void *timer_thread(void *unused) {
    taa_layer_work_cb(NULL);
    return NULL;
}

static void during_call(void) {
    int action = nested;
    nested = 0;
    /* The lock must not span arbitrary behavior execution. A second
     * thread must be able to take ownership even if the caller waits. */
    if (action == 1) {
        pthread_t th;
        assert(!pthread_create(&th,NULL,manual,NULL));
        pthread_join(th,NULL);
    } else if (action == 2) {
        clock_ms=session.end;
        pthread_t th;
        assert(!pthread_create(&th,NULL,timer_thread,NULL));
        pthread_join(th,NULL);
        assert(!visible);
    } else if (action == 3) {
        zmk_keymap_layer_deactivate(1);
        ++clock_ms;
        enter();
        ++clock_ms;
    } else if (action == 4) {
        clock_ms+=8;
        feed(INPUT_REL_Y,1,true);
    } else if (action == 5) {
        clock_ms+=9;
        struct zmk_behavior_binding inner={0x70004,"key"};
        __wrap_zmk_behavior_invoke_binding(&inner,(struct zmk_behavior_binding_event){2,1},true);
        taa_handle_state_changed(&(zmk_event_t){.key=&(struct zmk_keycode_state_changed){true}});
    } else if (action == 7) {
        struct zmk_behavior_binding child={0x70090,"key"};
        struct zmk_behavior_binding_event e={2,1};
        __wrap_zmk_behavior_invoke_binding(&child,e,true);
        __wrap_zmk_behavior_invoke_binding(&child,e,false);
    } else if (action == 6) {
        zmk_keymap_layer_deactivate(1);
    }
}

static void test_activity(void) {
    const bool enabled=cfg_extend_on_mouse_layer_key;
    const struct zmk_behavior_binding shortcut={0x107002b,"key"};
    const struct zmk_behavior_binding actions[]={
        shortcut,{0xc0224,"key"},{0xc0225,"key"},{11,"macro"},{12,"hold-tap"},{1,"button"}
    };
    for(unsigned i=0;i<sizeof actions/sizeof *actions;i++) {
        layout[1][2]=actions[i];
        restart();enter();
        int64_t end=session.end;
        clock_ms=end-1;
        assert(dispatch_at(1,true)==0 && written==1);
        assert(session.end==(enabled?clock_ms+30000:end) && due==session.end);
        ++clock_ms;taa_layer_work_cb(NULL);assert(visible==enabled);
        assert(!dispatch_at(1,false) && written==2 && output[0]==-output[1]);
        if(enabled) {
            assert(session.end==end+29999);
            clock_ms=session.end;taa_layer_work_cb(NULL);assert(!visible);
        }
    }
    puts("PASS Ctrl+Tab, back/forward, macro, hold-tap, button at deadline-1, release, stale work");
    layout[0][2]=layout[1][2]=layout[2][2]=shortcut;
    restart();enter();int64_t end=session.end;clock_ms+=700;
    assert(!dispatch_at(0,true)&&!dispatch_at(2,true)&&!dispatch_at(1,false));
    struct zmk_behavior_binding copy=shortcut;
    __wrap_zmk_behavior_invoke_binding(&copy,(struct zmk_behavior_binding_event){2,1},true);
    __wrap_zmk_behavior_invoke_binding(&copy,(struct zmk_behavior_binding_event){99,1},true);
    layout[1][2].behavior_dev="none";assert(!dispatch_at(1,true));
    layout[1][2].behavior_dev="trans";result=1;assert(dispatch_at(1,true)==1);
    layout[1][2].behavior_dev="custom";result=2;assert(dispatch_at(1,true)==2);
    result=-5;assert(dispatch_at(1,true)==-5);
    result=0;assert(session.end==end && written==9);
    puts("PASS lower/upper layers, release, copies/combo, none, trans, custom fall-through, error and return counts");
    restart();dispatch_at(1,true);assert(session.phase==TAA_PHASE_MONITORING&&!visible&&!session.end);
    feed(INPUT_REL_X,48,true);end=session.end;++clock_ms;dispatch_at(1,true);
    assert(session.phase==TAA_PHASE_ACTIVATION_PENDING && session.end==end && !visible);
    restart();manual(NULL);dispatch_at(1,true);assert(visible && !session.end);
    restart();enter();visible=false;++clock_ms;dispatch_at(1,true);assert(session.end==30100);
    for(int i=1;i<=6;i++) {
        restart();enter();clock_ms+=150;
        layout[1][2].behavior_dev="macro";nested=i;
        dispatch_at(1,true);
        if(i==1)assert(visible && session.phase==TAA_PHASE_MONITORING && !session.end);
        if(i==2||i==6)assert(!visible && session.phase==TAA_PHASE_MONITORING && !session.end);
        if(i==3)assert(visible && session.end==clock_ms-1+30000);
        if(i==4)assert(visible && session.end==clock_ms+30000);
        if(i==5)assert(visible && written==2 && session.end==(enabled?30250:30100));
    }
    puts("PASS TAA_PHASE_MONITORING/TAA_PHASE_ACTIVATION_PENDING/manual/inactive, concurrent takeover, expiry, new lease, nested motion/macro and external off");
    restart();enter();clock_ms+=300;feed(100,1,true);clock_ms+=10;dispatch_at(1,true);
    clock_ms+=50000;taa_layer_work_cb(NULL);assert(visible);feed(100,0,true);assert(due==clock_ms+30000);
    layout[1][2]=(struct zmk_behavior_binding){0x70004,"key"};
    explicit=1;clock_ms+=500;dispatch_at(1,true);assert(visible && session.end==clock_ms+30000-(enabled?0:500));
    explicit=0;dispatch_at(1,true);assert(!visible && written==3 && output[2]==0x70004);
    restart();enter();layout[1][2].param1=0x70090;dispatch_at(1,true);
    assert(visible==!cfg_exit_language && written==1 && output[0]==0x70090);
    /* Make the obsolete token's deadline later than a fresh lease to
     * independently exercise the generation check, even with max(). */
    restart();enter();
    struct taa_press stale=taa_begin_mouse_layer_press(1);
    zmk_keymap_layer_deactivate(1);++clock_ms;enter();
    stale.at=clock_ms+123;
    end=session.end;taa_accept_mouse_layer_press(stale);
    assert(session.end==end && due==end);
    layout[1][2]=(struct zmk_behavior_binding){0};
    puts(enabled?"PASS extension ON, drag and exit priority":"PASS extension OFF, drag and exit priority");
}

static void synthetic(uint32_t code, unsigned pos, unsigned layer, const char *dev, bool exit_now) {
    struct zmk_behavior_binding key={code,dev};
    struct zmk_behavior_binding_event event={pos,layer};
    restart(); enter(); clock_ms+=500;
    int64_t old=session.end;
    assert(!__wrap_zmk_behavior_invoke_binding(&key,event,true));
    assert(visible==!exit_now && session.end==(exit_now?0:old));
    assert(!__wrap_zmk_behavior_invoke_binding(&key,event,false));
    assert(written==2 && output[0]==(int)code && output[1]==-(int)code);
}

static void test_language(void) {
    const bool enabled=cfg_exit_language && cfg_exit_language_indirect;
    for (unsigned code=0x70090;code<=0x70094;code++) {
        synthetic(code,2,0,"key",enabled); /* tap child, ordinary position */
        synthetic(code,UINT32_MAX,255,"key",enabled); /* virtual combo */
        synthetic(code,2,1,"key",enabled); /* macro or dance child */
        synthetic(code,2,1,"macro",false);
        synthetic(code+0x50000,2,0,"key",false);
        for (unsigned mod=1;mod<=128;mod*=2) {
            explicit=mod; synthetic(code,2,1,"key",false); explicit=0;
            report.body.modifiers=mod; synthetic(code,2,1,"key",false); report.body.modifiers=0;
            synthetic(code|(mod<<24),2,1,"key",false);
        }
    }
    unsigned excluded[]={0x70095,0x70096,0x70097,0x70098,0x70087,0x70004,0x7001e,
                         0x70059,0x70052,0x70033,0x700e1};
    for (unsigned i=0;i<sizeof excluded/sizeof *excluded;i++)
        synthetic(excluded[i],2,1,"key",false);
    struct zmk_behavior_binding lang={0x70090,"key"};
    struct zmk_behavior_binding_event e={2,0};
    restart(); __wrap_zmk_behavior_invoke_binding(&lang,e,true);
    assert(!visible && session.phase==TAA_PHASE_MONITORING);
    restart();feed(INPUT_REL_X,48,true);
    __wrap_zmk_behavior_invoke_binding(&lang,e,true);
    assert(session.phase==(enabled?TAA_PHASE_MONITORING:TAA_PHASE_ACTIVATION_PENDING));
    taa_handle_state_changed(&(zmk_event_t){.key=&(struct zmk_keycode_state_changed){true}});
    taa_layer_work_cb(NULL);assert(!visible && session.phase==TAA_PHASE_MONITORING);
    restart();manual(NULL);__wrap_zmk_behavior_invoke_binding(&lang,e,true);
    assert(visible && session.phase==TAA_PHASE_MONITORING);
    restart();enter();__wrap_zmk_behavior_invoke_binding(&lang,e,false);
    assert(visible && written==1);
    feed(100,1,true);clock_ms+=31000;taa_layer_work_cb(NULL);assert(visible);
    __wrap_zmk_behavior_invoke_binding(&lang,e,true);
    assert(visible==!enabled && session.held);
    feed(100,0,true);assert(!session.held && visible==!enabled);
    restart();enter();clock_ms=session.end;taa_layer_work_cb(NULL);assert(!visible);
    enter(); /* delayed output acts on the currently active lease */
    __wrap_zmk_behavior_invoke_binding(&lang,e,true);
    assert(visible==!enabled);
    restart(); enter(); clock_ms+=10;
    layout[1][2]=(struct zmk_behavior_binding){11,"macro"};
    nested=7;
    dispatch_at(1,true); dispatch_at(1,false);
    assert(visible==!enabled && written==4 && output[0]==11 && output[1]==0x70090 &&
           output[2]==-0x70090 && output[3]==-11);
    assert(session.end==(enabled?0:(cfg_extend_on_mouse_layer_key?30110:30100)));
    printf("PASS language master=%d indirect=%d virtual positions, modifiers, releases, drag, delayed output\n",
           cfg_exit_language,cfg_exit_language_indirect);
}

#ifdef TAA_EXIT_MODE_POSITION
static void taa_position_exit(void) {
    taa_begin_position_dispatch();taa_end_position_dispatch();
}
static void options_test(void) {
    restart();
    feed(INPUT_REL_X,0,false);feed(INPUT_REL_Y,0,true);
    assert(session.phase==TAA_PHASE_MONITORING);
    if (!profile.distance) {
        feed(INPUT_REL_X,1,false); assert(session.phase==TAA_PHASE_MONITORING);
        feed(INPUT_REL_Y,0,true); assert(session.phase==TAA_PHASE_ACTIVATION_PENDING);
        taa_layer_work_cb(NULL); assert(visible);
        restart();
        feed(INPUT_REL_X,1,false);
        taa_handle_state_changed(&(zmk_event_t){.key=&(struct zmk_keycode_state_changed){true}});
        clock_ms+=50; feed(INPUT_REL_Y,0,true); assert(!visible && session.phase==TAA_PHASE_MONITORING);
    }
    /* Reject wrong pairs; preserve stream boundaries at threshold zero. */
    restart();
    struct input_event x={INPUT_EV_REL,INPUT_REL_X,123,true};
    observer.handle_event(NULL,&x,2,TAA_TIMEOUT_MS,NULL);
    observer.handle_event(NULL,&x,1,TAA_TIMEOUT_MS+1,NULL);
    assert(session.phase==TAA_PHASE_MONITORING);
    struct zmk_input_processor_state other={1};
    feed(INPUT_REL_X,99,false);
    x.value=0;
    observer.handle_event(NULL,&x,1,TAA_TIMEOUT_MS,&other);
    assert(session.phase==TAA_PHASE_MONITORING);
    restart();feed(INPUT_REL_X,1,true);taa_layer_work_cb(NULL);assert(visible==!profile.distance);
    restart();feed(INPUT_REL_WHEEL,0,true);taa_layer_work_cb(NULL);assert(visible==profile.all_events);
    restart();feed(100,0,true);taa_layer_work_cb(NULL);assert(visible==profile.all_events);
    restart();feed(27,1,true);taa_layer_work_cb(NULL);assert(visible==profile.all_events);
    restart();
    feed(INPUT_REL_WHEEL,1,true);taa_layer_work_cb(NULL);assert(visible==profile.all_events);
    restart();feed(100,1,true);taa_layer_work_cb(NULL);assert(visible==profile.all_events);
    restart();enter();feed(100,1,true);clock_ms+=50000;taa_layer_work_cb(NULL);
    assert(visible==(!profile.idle || profile.drag_hold));
    feed(100,0,true);assert(!session.held);
    restart();enter();
    layout[1][2]=(struct zmk_behavior_binding){0x70033,"key"};
    clock_ms+=7;
    dispatch_at(1,true);dispatch_at(1,false);
    assert(visible==!TAA_EXIT_MODE_KEYCODE && written==2 && output[0]==0x70033 && output[1]==-0x70033);
    restart();enter();layout[1][2].param1=0x70090;
    dispatch_at(1,true);dispatch_at(1,false);assert(visible==!TAA_EXIT_MODE_KEYCODE);
    restart();enter();
    if (!profile.idle) {
        assert(!session.end && due==clock_ms && !taa_begin_mouse_layer_press(1).lease);
        clock_ms+=100000000;feed(INPUT_REL_X,1,true);taa_layer_work_cb(NULL);
        assert(visible && !session.end && due==100);
    }
    taa_position_exit();assert(!visible);
    restart();manual(NULL);taa_position_exit();assert(visible);
    restart();feed(INPUT_REL_X,48,true);assert(session.phase==TAA_PHASE_ACTIVATION_PENDING);
    taa_position_exit();taa_layer_work_cb(NULL);assert(!visible && session.phase==TAA_PHASE_MONITORING);
    restart();enter();feed(101,1,true);taa_position_exit();assert(!visible);
    feed(101,0,true);assert(!session.held);
    if (profile.idle && profile.drag_hold) {
        restart();enter();feed(100,1,true);clock_ms+=120000;taa_layer_work_cb(NULL);assert(visible);
        zmk_keymap_layer_deactivate(1);assert(!visible && session.held);
        /* The first physical press survived manual layer-off. Another key
         * mapped to the same button must not release that earlier press. */
        enter();feed(100,1,true);feed(100,0,true);assert(session.held);
        clock_ms+=profile.idle;taa_layer_work_cb(NULL);assert(visible);
        feed(100,0,true);assert(!session.held);
        clock_ms+=profile.idle;taa_layer_work_cb(NULL);assert(!visible);
    }
    printf("PASS timeout=%u distance=%u drag=%u all=%u keycode=%d\n",
           profile.idle,profile.distance,profile.drag_hold,profile.all_events,TAA_EXIT_MODE_KEYCODE);
}

#endif

int main(void) {
#ifdef OPTIONS_ONLY
    options_test();
    return 0;
#endif
    test_language();
    test_activity();
    for(int x=-50;x<=50;x++) for(int y=-50;y<=50;y++) {
        restart();
        feed(INPUT_REL_Y,y,false);
        assert(session.phase==TAA_PHASE_MONITORING);
        feed(INPUT_REL_X,x,true);
        taa_layer_work_cb(NULL);
        assert(visible==(x*x+y*y>=48*48));
    }
    restart();
    feed(INPUT_REL_X,47,true);
    clock_ms+=100;
    feed(INPUT_REL_X,1,true);
    assert(session.phase==TAA_PHASE_MONITORING);
    clock_ms+=99;
    feed(INPUT_REL_X,-49,true);
    assert(session.phase==TAA_PHASE_ACTIVATION_PENDING);
    puts("PASS 10201 signed vectors, unchanged reports, fixed window boundaries");
    layout[0][0]=(struct zmk_behavior_binding){0x70004,"key"};
    layout[0][1]=(struct zmk_behavior_binding){0x7000d,"key"};
    layout[1][1]=(struct zmk_behavior_binding){1,"button"};
    send(0,true);
    taa_layer_work_cb(NULL);
    assert(!visible);
    clock_ms+=49;
    feed(INPUT_REL_Y,99,true);
    assert(session.phase==TAA_PHASE_MONITORING);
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
          (((u==0x33)||(u>=30&&u<=39)||(u>=89&&u<=98)||(cfg_exit_language&&u>=144&&u<=148))&&!m);
        assert(taa_is_exit_keycode(&profile,0x70000+u,m)==expected);
        assert(taa_is_exit_keycode(&profile,(m<<24)|0x70000|u,0)==expected);
        assert(!taa_is_exit_keycode(&profile,0xc0000+u,m));
    }
    struct taa_options alt={.extra=(uint32_t[]){0x70033,0x70038},.length=2};
    assert(taa_is_exit_keycode(&alt,0x70033,0)&&!taa_is_exit_keycode(&alt,0x70033,2)&&!taa_is_exit_keycode(&alt,0x70004,0));
    puts("PASS 65536 usage/modifier pairs each for held, encoded, consumer page and optional symbols");
    for(unsigned code=0x70090;code<=0x70094;code++) {
        struct taa_options disabled=profile;
        disabled.accept[TAA_KIND_LANGUAGE]=false;
        disabled.extra=&code;
        disabled.length=1;
        assert(!taa_is_exit_keycode(&disabled,code,0));
        layout[0][2]=(struct zmk_behavior_binding){code,"key"};
        if (!cfg_exit_language) {
            restart(); enter(); send(2,true); send(2,false);
            assert(visible && written==2 && output[0]==(int)code && output[1]==-(int)code);
            continue;
        }
        restart();enter();
        struct zmk_behavior_binding nested=layout[0][2];
        /* Indirect tap or macro with identical position and code, then a combo. */
        __wrap_zmk_behavior_invoke_binding(&nested,(struct zmk_behavior_binding_event){2,0},true);
        __wrap_zmk_behavior_invoke_binding(&nested,(struct zmk_behavior_binding_event){3,0},true);
        assert(visible==!cfg_exit_language_indirect);
        restart();enter();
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
    puts("PASS LANG1-5 direct, nested J, higher layer, manual, indirect switch, group before extras");
    restart();
    feed(INPUT_REL_HWHEEL,7,true);feed(100,1,true);feed(100,0,true);taa_layer_work_cb(NULL);assert(!visible);
    enter();
    for(int i=0;i<3;i++) {
        clock_ms+=29999;feed(INPUT_REL_Y+i,-1,true);clock_ms++;taa_layer_work_cb(NULL);assert(visible);
    }
    feed(100,1,true);feed(104,1,true);clock_ms+=40000;taa_layer_work_cb(NULL);assert(visible);
    feed(100,0,true);clock_ms+=40000;taa_layer_work_cb(NULL);assert(visible);
    feed(104,0,true);assert(due==clock_ms+30000);
    clock_ms+=29999;taa_layer_work_cb(NULL);assert(visible);clock_ms++;taa_layer_work_cb(NULL);assert(!visible);
    puts("PASS wheel/button cannot start, XY/wheels renew, two-button hold, last release and stale alarms");
    restart();enter();feed(100,1,true);send(0,true);assert(!visible);
    feed(100,0,true);taa_layer_work_cb(NULL);assert(!visible);
    restart();taa_handle_state_changed(&(zmk_event_t){.key=&(struct zmk_keycode_state_changed){true}});
    feed(INPUT_REL_X,999,true);taa_layer_work_cb(NULL);assert(!visible);
    clock_ms+=50;enter();clock_ms+=29999;feed(INPUT_REL_X,1,true);
    clock_ms++;taa_layer_work_cb(NULL);assert(visible);zmk_keymap_layer_deactivate(1);
    assert(session.phase==TAA_PHASE_MONITORING);manual(NULL);clock_ms+=40000;taa_layer_work_cb(NULL);assert(visible);
    puts("PASS typing during drag, guard from key event, X renewal, external off and manual re-entry");
    restart();manual(NULL);feed(INPUT_REL_Y,70,true);send(0,true);taa_layer_work_cb(NULL);assert(visible);
    for(int i=0;i<500;i++) {
        restart();enter();clock_ms+=30000;
        pthread_t thread;
        assert(!pthread_create(&thread,NULL,manual,NULL));
        if(i%2) taa_layer_work_cb(NULL); else send(0,true);
        pthread_join(thread,NULL);
        assert(visible && session.phase==TAA_PHASE_MONITORING);
    }
    puts("PASS manual layer first, 500 concurrent takeovers against expiry or typing");
}
